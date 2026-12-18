"""Bridge the Tkinter GUI to one persistent C CLI process."""
from __future__ import annotations
import os
import queue
import subprocess
import threading
from pathlib import Path
from typing import Any, Sequence

from protocol import ProtocolError, decode_response, encode_request

class ControllerError(RuntimeError):
    """Base exception for controller failures."""

class ProcessError(ControllerError):
    """The C executable could not be started or has exited."""

class ResponseTimeout(ControllerError):
    """The C process did not answer before the configured timeout."""

class CCommandError(ControllerError):
    """The C application rejected a valid request."""

class KVStoreController:
    """Own a persistent C child process; Python does not store key-value data.

    The C executable must accept --json and implement the JSON Lines contract
    documented in docs/MEMBER_7 - INTEGRATION REPORT/gui_integration.md.
    """
    def __init__(self, executable: str | os.PathLike | Sequence[str] | None = None,
                 timeout: float = 3.0, cwd: str | os.PathLike | None = None):
        if timeout <= 0:
            raise ValueError("timeout must be greater than zero")
        project_root = Path(__file__).resolve().parents[1]
        default_exe = project_root / "Integration" / "build" / "bin" / ("kvstore.exe" if os.name == "nt" else "kvstore")
        self.command = ([str(default_exe), "--json"] if executable is None
                        else ([str(x) for x in executable] if isinstance(executable, (list, tuple))
                              else [str(executable), "--json"]))
        self.timeout = timeout
        self.cwd = str(cwd) if cwd is not None else str(project_root)
        self._process: subprocess.Popen | None = None
        self._responses: queue.Queue[str | None] = queue.Queue()
        self._lock = threading.Lock()

    @property
    def is_running(self) -> bool:
        return self._process is not None and self._process.poll() is None

    def start(self) -> None:
        if self.is_running:
            return
        if self._process is not None:
            raise ProcessError("C process has exited; create a new controller to restart it")
        try:
            self._process = subprocess.Popen(
                self.command, cwd=self.cwd, stdin=subprocess.PIPE,
                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                text=True, encoding="utf-8", errors="replace", bufsize=1)
        except (OSError, ValueError) as exc:
            raise ProcessError(f"Could not start C executable: {exc}") from exc
        threading.Thread(target=self._read_stdout, daemon=True).start()

    def _read_stdout(self) -> None:
        assert self._process is not None and self._process.stdout is not None
        try:
            for line in self._process.stdout:
                self._responses.put(line.rstrip("\r\n"))
        finally:
            self._responses.put(None)

    def request(self, command: str, **params: Any) -> dict[str, Any]:
        message = encode_request(command, **params)
        with self._lock:
            self.start()
            assert self._process is not None and self._process.stdin is not None
            if self._process.poll() is not None:
                raise ProcessError(f"C process exited with code {self._process.returncode}")
            try:
                self._process.stdin.write(message + "\n")
                self._process.stdin.flush()
            except (BrokenPipeError, OSError) as exc:
                raise ProcessError("Could not write to C process") from exc
            try:
                line = self._responses.get(timeout=self.timeout)
            except queue.Empty as exc:
                self.close(force=True)
                raise ResponseTimeout(f"No response within {self.timeout:g} seconds") from exc
            if line is None:
                code = self._process.poll()
                raise ProcessError(f"C process closed its output (exit code: {code})")
            try:
                response = decode_response(line)
            except ProtocolError as exc:
                raise ControllerError(str(exc)) from exc
            if not response["ok"]:
                raise CCommandError(str(response.get("error", "C command failed")))
            return response

    def set(self, key: str, value: str) -> dict[str, Any]:
        return self.request("SET", key=key, value=value)
    def get(self, key: str) -> dict[str, Any]:
        return self.request("GET", key=key)
    def delete(self, key: str) -> dict[str, Any]:
        return self.request("DELETE", key=key)
    def exists(self, key: str) -> dict[str, Any]:
        return self.request("EXISTS", key=key)
    def size(self) -> dict[str, Any]:
        return self.request("SIZE")
    def clear(self) -> dict[str, Any]:
        return self.request("CLEAR")
    def keys(self) -> dict[str, Any]:
        return self.request("KEYS")
    def dump(self) -> dict[str, Any]:
        return self.request("DUMP")
    def help(self) -> dict[str, Any]:
        return self.request("HELP")

    def close(self, force: bool = False) -> None:
        process = self._process
        if process is None:
            return
        if process.poll() is None:
            if not force and process.stdin is not None:
                try:
                    process.stdin.write(encode_request("EXIT") + "\n")
                    process.stdin.flush()
                    process.wait(timeout=self.timeout)
                except (OSError, subprocess.TimeoutExpired):
                    process.terminate()
            else:
                process.terminate()
            try:
                process.wait(timeout=1.0)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
        for stream in (process.stdin, process.stdout):
            if stream is not None:
                stream.close()
        self._process = None

    def __enter__(self) -> "KVStoreController":
        self.start()
        return self

    def __exit__(self, exc_type, exc, tb) -> None:
        self.close()


# Exported names expected by Member 6's frontend (app.py looks for
# KVStoreController / StoreController / Controller) and by Member 7's own
# tests (which import KVController).
StoreController = KVStoreController
Controller = KVStoreController
KVController = KVStoreController
