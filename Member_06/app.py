"""Entry point and controller wiring for Member 6's Tkinter GUI.

In production, this module loads Member 7's C-process controller from
``Member_07/controller.py``. If the live backend cannot be loaded, it falls
back to ``DevMockController`` (strictly for development/testing, as permitted
by ``docs/report/architecture.md``; ``--live`` disables the fallback).
"""

from __future__ import annotations

import argparse
import importlib.util
from pathlib import Path
import sys
import tkinter as tk
from typing import Any, Dict, Optional, Sequence, Tuple

try:
    from .ui import ControllerResponse, KVStoreUI, StoreController
except ImportError:
    from ui import ControllerResponse, KVStoreUI, StoreController


class DevMockController:
    """DEVELOPMENT-ONLY MOCK implementing ``StoreController`` per ``hash_table.h``.

    This class exists solely so Member 6 can develop and test the Tkinter
    frontend before Member 7 finishes ``controller.py``. The final integrated
    application must use Member 7's real C-process controller.
    """

    def __init__(self) -> None:
        self._store: Dict[str, str] = {}
        self._connected: bool = True

    def _require_connected(self) -> None:
        if not self._connected:
            raise RuntimeError("Mock backend session is closed.")

    def set(self, key: str, value: str) -> ControllerResponse:
        self._require_connected()
        if not isinstance(key, str) or key == "":
            return ControllerResponse(
                ok=False,
                command="SET",
                message="Invalid key: empty key is rejected.",
                size=len(self._store),
            )
        if value is None:
            return ControllerResponse(
                ok=False,
                command="SET",
                message="Invalid value: NULL value is rejected.",
                size=len(self._store),
            )
        existed = key in self._store
        self._store[key] = value
        action = "Updated" if existed else "Inserted"
        return ControllerResponse(
            ok=True,
            command="SET",
            message=f"{action} key '{key}'.",
            value=value,
            size=len(self._store),
        )

    def get(self, key: str) -> ControllerResponse:
        self._require_connected()
        if not isinstance(key, str) or key == "":
            return ControllerResponse(
                ok=False,
                command="GET",
                message="Invalid key: empty key is rejected.",
                size=len(self._store),
            )
        if key not in self._store:
            return ControllerResponse(
                ok=True,
                command="GET",
                message=f"Key '{key}' not found.",
                value=None,
                size=len(self._store),
            )
        val = self._store[key]
        return ControllerResponse(
            ok=True,
            command="GET",
            message=f"Retrieved key '{key}'.",
            value=val,
            size=len(self._store),
        )

    def exists(self, key: str) -> ControllerResponse:
        self._require_connected()
        if not isinstance(key, str) or key == "":
            return ControllerResponse(
                ok=False,
                command="EXISTS",
                message="Invalid key: empty key is rejected.",
                exists=False,
                size=len(self._store),
            )
        present = key in self._store
        return ControllerResponse(
            ok=True,
            command="EXISTS",
            message=f"Key '{key}' {'exists (1)' if present else 'does not exist (0)'}.",
            exists=present,
            size=len(self._store),
        )

    def delete(self, key: str) -> ControllerResponse:
        self._require_connected()
        if not isinstance(key, str) or key == "":
            return ControllerResponse(
                ok=False,
                command="DELETE",
                message="Invalid key: empty key is rejected.",
                deleted=False,
                size=len(self._store),
            )
        if key in self._store:
            del self._store[key]
            return ControllerResponse(
                ok=True,
                command="DELETE",
                message=f"Deleted key '{key}'.",
                deleted=True,
                size=len(self._store),
            )
        return ControllerResponse(
            ok=True,
            command="DELETE",
            message=f"Key '{key}' not found; nothing deleted.",
            deleted=False,
            size=len(self._store),
        )

    def size(self) -> ControllerResponse:
        self._require_connected()
        count = len(self._store)
        return ControllerResponse(
            ok=True,
            command="SIZE",
            message=f"Table contains {count} entr{'y' if count == 1 else 'ies'}.",
            size=count,
        )

    def keys(self) -> ControllerResponse:
        self._require_connected()
        return ControllerResponse(
            ok=True,
            command="KEYS",
            message=f"{len(self._store)} entr{'y' if len(self._store) == 1 else 'ies'} found.",
            keys=sorted(self._store.keys()),
            size=len(self._store),
        )

    def dump(self) -> ControllerResponse:
        self._require_connected()
        entries = {k: self._store[k] for k in sorted(self._store.keys())}
        return ControllerResponse(
            ok=True,
            command="DUMP",
            message=f"{len(self._store)} entr{'y' if len(self._store) == 1 else 'ies'} dumped.",
            entries=entries,
            size=len(self._store),
        )

    def clear(self) -> ControllerResponse:
        self._require_connected()
        self._store.clear()
        return ControllerResponse(
            ok=True,
            command="CLEAR",
            message="Cleared all entries; bucket array retained.",
            size=0,
        )

    def is_connected(self) -> bool:
        return self._connected

    def close(self) -> None:
        self._connected = False


class Member7ControllerAdapter:
    """Normalizes Member 7 controller return values into ``ControllerResponse``."""

    def __init__(self, target: Any) -> None:
        self._target = target

    @staticmethod
    def _normalize(command: str, result: Any) -> ControllerResponse:
        if isinstance(result, ControllerResponse):
            return result
        if isinstance(result, dict):
            return ControllerResponse(
                ok=bool(result.get("ok", result.get("success", True))),
                command=str(result.get("command", command)),
                message=str(result.get("message", "")),
                value=result.get("value"),
                exists=result.get("exists"),
                deleted=result.get("deleted"),
                size=result.get("size"),
                keys=result.get("keys"),
                raw=str(result.get("raw", "")),
            )
        return ControllerResponse(
            ok=True,
            command=command,
            message=str(result),
            raw=str(result),
        )

    def set(self, key: str, value: str) -> ControllerResponse:
        return self._normalize("SET", self._target.set(key, value))

    def get(self, key: str) -> ControllerResponse:
        return self._normalize("GET", self._target.get(key))

    def exists(self, key: str) -> ControllerResponse:
        return self._normalize("EXISTS", self._target.exists(key))

    def delete(self, key: str) -> ControllerResponse:
        return self._normalize("DELETE", self._target.delete(key))

    def size(self) -> ControllerResponse:
        return self._normalize("SIZE", self._target.size())

    def clear(self) -> ControllerResponse:
        return self._normalize("CLEAR", self._target.clear())

    def keys(self) -> ControllerResponse:
        return self._normalize("KEYS", self._target.keys())

    def dump(self) -> ControllerResponse:
        return self._normalize("DUMP", self._target.dump())

    def is_connected(self) -> bool:
        fn = getattr(self._target, "is_connected", None)
        return bool(fn()) if callable(fn) else True

    def close(self) -> None:
        fn = getattr(self._target, "close", None)
        if callable(fn):
            fn()


def _find_repo_root(start: Path) -> Path:
    for candidate in (start, *start.parents):
        if (candidate / "Member_07").is_dir() and (candidate / "Integration").is_dir():
            return candidate
    return start


def _load_member7_controller() -> Optional[StoreController]:
    repo_root = _find_repo_root(Path(__file__).resolve().parent)
    m7_dir = repo_root / "Member_07"
    m7_file = m7_dir / "controller.py"
    if not m7_file.is_file() or m7_file.stat().st_size == 0:
        return None

    m7_dir_str = str(m7_dir)
    if m7_dir_str not in sys.path:
        sys.path.insert(0, m7_dir_str)

    spec = importlib.util.spec_from_file_location("member7_controller", m7_file)
    if spec is None or spec.loader is None:
        return None
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)

    for attr in ("KVStoreController", "StoreController", "Controller"):
        cls = getattr(module, attr, None)
        if callable(cls):
            return Member7ControllerAdapter(cls())
    raise RuntimeError(
        f"Member 7 controller found at '{m7_file}', but no KVStoreController/StoreController/Controller class was exported."
    )


def load_controller(
    *, use_mock: bool = False, strict_live: bool = False
) -> Tuple[StoreController, bool]:
    """Load Member 7's live controller or fall back to ``DevMockController``.

    Returns ``(controller, is_mock)``.
    """
    if use_mock and strict_live:
        raise ValueError("Cannot specify both --mock and --live.")

    if not use_mock:
        live = _load_member7_controller()
        if live is not None:
            return live, False
        if strict_live:
            raise RuntimeError(
                "Member 7 backend ('Member_07/controller.py') "
                "is not implemented yet. Run without --live (or pass --mock) for dev mock mode."
            )

    return DevMockController(), True


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Launch Member 6's Tkinter GUI for the CLI In-Memory Key-Value Store."
    )
    parser.add_argument(
        "--mock",
        action="store_true",
        help="Force development-only mock backend even if Member 7's controller exists.",
    )
    parser.add_argument(
        "--live",
        action="store_true",
        help="Require Member 7's real C-process controller and fail if unavailable.",
    )
    parser.add_argument(
        "--title",
        default="CLI In-Memory Key-Value Store",
        help="Optional window title.",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    args = build_arg_parser().parse_args(argv)
    controller, is_mock = load_controller(use_mock=args.mock, strict_live=args.live)

    root = tk.Tk()
    KVStoreUI(root, controller, is_mock=is_mock, window_title=args.title)
    root.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
