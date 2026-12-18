"""Tkinter frontend for the CLI In-Memory Key-Value Store (Member 6).

This module contains only UI components, input validation, and a clean
controller protocol boundary. It never implements its own hash table or
in-memory key-value dictionary; all store operations go through the injected
``StoreController`` (Member 7's C-process controller in production, or a
development-only mock during isolated frontend work).
"""

from __future__ import annotations

from dataclasses import dataclass
from datetime import datetime
from pathlib import Path
import tkinter as tk
from tkinter import messagebox, ttk
from typing import Callable, Optional, Protocol, Tuple


@dataclass(frozen=True)
class ControllerResponse:
    """Normalized response returned by a ``StoreController`` implementation."""

    ok: bool
    command: str
    message: str
    value: Optional[str] = None
    exists: Optional[bool] = None
    deleted: Optional[bool] = None
    size: Optional[int] = None
    keys: Optional[list[str]] = None
    entries: Optional[dict[str, str]] = None
    raw: str = ""


class StoreController(Protocol):
    """Contract between Member 6 (GUI frontend) and Member 7 (GUI backend)."""

    def set(self, key: str, value: str) -> ControllerResponse:
        """Insert or update ``key`` with ``value``."""

    def get(self, key: str) -> ControllerResponse:
        """Retrieve the value stored for ``key``."""

    def exists(self, key: str) -> ControllerResponse:
        """Check whether ``key`` exists in the table."""

    def delete(self, key: str) -> ControllerResponse:
        """Delete ``key`` from the table."""

    def size(self) -> ControllerResponse:
        """Return the number of stored entries in ``response.size``."""

    def clear(self) -> ControllerResponse:
        """Remove all entries while keeping the hash table allocated."""

    def dump(self) -> ControllerResponse:
        """Dump all key/value pairs currently stored."""

    def is_connected(self) -> bool:
        """Return True if the underlying backend session is active."""

    def close(self) -> None:
        """Shut down the backend session cleanly."""


def _unquote_token(token: str) -> str:
    """Strip matching surrounding single or double quotes if present."""
    if len(token) >= 2 and token[0] == token[-1] and token[0] in ('"', "'"):
        return token[1:-1]
    return token


def parse_cli_command(line: str) -> Tuple[str, Tuple[str, ...]]:
    """Parse a single quick-command line into ``(COMMAND, args)``.

    Supported commands mirror the C CLI contract:
      - ``SET <key> [value]`` (omitted value or ``""``/``''`` -> empty string)
      - ``GET <key>``
      - ``EXISTS <key>``
      - ``DELETE <key>`` (alias ``DEL``)
      - ``SIZE``, ``CLEAR``, ``HELP``, ``EXIT`` (alias ``QUIT``)
    """
    stripped = line.strip()
    if not stripped:
        raise ValueError("Enter a command (e.g., SET user alice, GET user, SIZE).")

    parts = stripped.split(None, 1)
    cmd = parts[0].upper()
    rest = parts[1].strip() if len(parts) > 1 else ""

    if cmd == "DEL":
        cmd = "DELETE"
    elif cmd == "QUIT":
        cmd = "EXIT"

    if cmd in {"SIZE", "CLEAR", "KEYS", "DUMP", "HELP", "EXIT"}:
        if rest:
            raise ValueError(f"{cmd} does not take any arguments.")
        return cmd, ()

    if cmd in {"GET", "EXISTS", "DELETE"}:
        if not rest:
            raise ValueError(f"{cmd} requires a non-empty key.")
        if rest in {'""', "''"}:
            return cmd, ("",)
        if len(rest.split()) > 1 and not (
            len(rest) >= 2 and rest[0] == rest[-1] and rest[0] in ('"', "'")
        ):
            raise ValueError(f"{cmd} accepts only a single key argument.")
        return cmd, (_unquote_token(rest),)

    if cmd == "SET":
        if not rest:
            raise ValueError("SET requires a key (e.g., SET mykey myvalue).")
        if rest[0] in ('"', "'"):
            quote = rest[0]
            end_idx = rest.find(quote, 1)
            if end_idx == -1:
                raise ValueError("Unclosed quote in SET key.")
            key = rest[1:end_idx]
            val_part = rest[end_idx + 1 :].strip()
        else:
            split_kv = rest.split(None, 1)
            key = split_kv[0]
            val_part = split_kv[1] if len(split_kv) > 1 else ""
        value = _unquote_token(val_part) if val_part else ""
        return "SET", (key, value)

    raise ValueError(
        f"Unknown command '{cmd}'. Use SET, GET, EXISTS, DELETE, SIZE, CLEAR, HELP, or EXIT."
    )


class KVStoreUI:
    """Tkinter desktop frontend for the C in-memory key-value store."""

    _PALETTE = {
        "bg": "#F1F5F9",
        "card": "#FFFFFF",
        "border": "#CBD5E1",
        "header_bg": "#0F172A",
        "header_fg": "#F8FAFC",
        "header_sub": "#94A3B8",
        "text": "#0F172A",
        "muted": "#475569",
        "accent": "#0284C7",
        "accent_hover": "#0369A1",
        "danger": "#DC2626",
        "danger_hover": "#B91C1C",
        "ok_bg": "#DCFCE7",
        "ok_fg": "#166534",
        "warn_bg": "#FEF3C7",
        "warn_fg": "#92400E",
        "err_bg": "#FEE2E2",
        "err_fg": "#991B1B",
        "miss_bg": "#E2E8F0",
        "miss_fg": "#334155",
        "code_bg": "#F8FAFC",
    }

    def __init__(
        self,
        root: tk.Tk,
        controller: StoreController,
        *,
        is_mock: bool = False,
        window_title: str = "CLI In-Memory Key-Value Store",
        confirm_clear: Optional[Callable[[], bool]] = None,
        assets_dir: Optional[Path] = None,
    ) -> None:
        self.root = root
        self.controller = controller
        self.is_mock = is_mock
        self._confirm_clear = confirm_clear
        self._assets_dir = assets_dir or (Path(__file__).resolve().parent / "assets")
        self._icon_image: Optional[tk.PhotoImage] = None
        self._last_copyable_value: Optional[str] = None
        self._closed = False

        self.key_var = tk.StringVar()
        self.value_var = tk.StringVar()
        self.quick_cmd_var = tk.StringVar()
        self.size_var = tk.StringVar(value="Entries: 0")
        self.result_status_var = tk.StringVar(value="READY")
        self.result_message_var = tk.StringVar(
            value="Enter a key and choose an operation, or use the quick command bar."
        )
        self.result_value_var = tk.StringVar(value="—")
        self.backend_status_var = tk.StringVar()

        self._configure_window(window_title)
        self._configure_styles()
        self._build_layout()
        self._bind_shortcuts()
        self._refresh_backend_badge()
        self.handle_size(silent_log=True)

    # ------------------------------------------------------------------
    # Window & styling setup
    # ------------------------------------------------------------------

    def _configure_window(self, window_title: str) -> None:
        self.root.title(window_title)
        self.root.geometry("920x680")
        self.root.minsize(780, 580)
        self.root.configure(bg=self._PALETTE["bg"])
        self.root.protocol("WM_DELETE_WINDOW", self.handle_exit)

        icon_path = self._assets_dir / "app_icon.png"
        if icon_path.is_file():
            try:
                self._icon_image = tk.PhotoImage(file=str(icon_path))
                self.root.iconphoto(True, self._icon_image)
            except tk.TclError:
                self._icon_image = None

    def _configure_styles(self) -> None:
        style = ttk.Style(self.root)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        p = self._PALETTE
        style.configure("App.TFrame", background=p["bg"])
        style.configure("Card.TFrame", background=p["card"], relief="flat")
        style.configure(
            "CardTitle.TLabel",
            background=p["card"],
            foreground=p["text"],
            font=("Segoe UI", 11, "bold"),
        )
        style.configure(
            "FieldLabel.TLabel",
            background=p["card"],
            foreground=p["text"],
            font=("Segoe UI", 9, "bold"),
        )
        style.configure(
            "Muted.TLabel",
            background=p["card"],
            foreground=p["muted"],
            font=("Segoe UI", 9),
        )
        style.configure(
            "Primary.TButton",
            background=p["accent"],
            foreground="#FFFFFF",
            font=("Segoe UI", 9, "bold"),
            padding=(12, 6),
            borderwidth=0,
        )
        style.map(
            "Primary.TButton",
            background=[("active", p["accent_hover"]), ("pressed", p["accent_hover"])],
        )
        style.configure(
            "Secondary.TButton",
            background="#E2E8F0",
            foreground=p["text"],
            font=("Segoe UI", 9, "bold"),
            padding=(11, 6),
            borderwidth=0,
        )
        style.map("Secondary.TButton", background=[("active", "#CBD5E1")])
        style.configure(
            "Danger.TButton",
            background=p["danger"],
            foreground="#FFFFFF",
            font=("Segoe UI", 9, "bold"),
            padding=(11, 6),
            borderwidth=0,
        )
        style.map("Danger.TButton", background=[("active", p["danger_hover"])])
        style.configure(
            "Log.Treeview",
            background=p["card"],
            fieldbackground=p["card"],
            foreground=p["text"],
            rowheight=24,
            font=("Consolas", 9),
        )
        style.configure(
            "Log.Treeview.Heading",
            background="#E2E8F0",
            foreground=p["text"],
            font=("Segoe UI", 9, "bold"),
        )

    # ------------------------------------------------------------------
    # Layout builders
    # ------------------------------------------------------------------

    def _build_layout(self) -> None:
        self._build_header()

        body = ttk.Frame(self.root, style="App.TFrame", padding=(16, 14, 16, 16))
        body.pack(fill="both", expand=True)
        body.columnconfigure(0, weight=1)
        body.rowconfigure(2, weight=1)

        self._build_operations_card(body)
        self._build_result_card(body)
        self._build_log_card(body)

    def _build_header(self) -> None:
        p = self._PALETTE
        header = tk.Frame(self.root, bg=p["header_bg"], padx=18, pady=12)
        header.pack(fill="x")

        left = tk.Frame(header, bg=p["header_bg"])
        left.pack(side="left", fill="x", expand=True)

        tk.Label(
            left,
            text="In-Memory Key-Value Store",
            bg=p["header_bg"],
            fg=p["header_fg"],
            font=("Segoe UI", 14, "bold"),
        ).pack(anchor="w")

        right = tk.Frame(header, bg=p["header_bg"])
        right.pack(side="right")

        self.size_badge = tk.Label(
            right,
            textvariable=self.size_var,
            bg="#1E293B",
            fg="#E2E8F0",
            font=("Consolas", 10, "bold"),
            padx=10,
            pady=4,
        )
        self.size_badge.pack(side="left")

    def _make_card(self, parent: ttk.Frame, row: int, pady: Tuple[int, int]) -> tk.Frame:
        p = self._PALETTE
        outer = tk.Frame(
            parent,
            bg=p["card"],
            highlightbackground=p["border"],
            highlightthickness=1,
            padx=14,
            pady=12,
        )
        outer.grid(row=row, column=0, sticky="nsew", pady=pady)
        return outer

    def _build_operations_card(self, parent: ttk.Frame) -> None:
        card = self._make_card(parent, row=0, pady=(0, 10))
        card.columnconfigure(1, weight=1)
        card.columnconfigure(3, weight=1)

        ttk.Label(card, text="Store Operations", style="CardTitle.TLabel").grid(
            row=0, column=0, columnspan=4, sticky="w", pady=(0, 8)
        )

        ttk.Label(card, text="Key (non-empty):", style="FieldLabel.TLabel").grid(
            row=1, column=0, sticky="w", padx=(0, 8), pady=4
        )
        self.key_entry = ttk.Entry(card, textvariable=self.key_var, font=("Consolas", 10))
        self.key_entry.grid(row=1, column=1, sticky="ew", padx=(0, 14), pady=4)

        ttk.Label(card, text="Value (empty allowed):", style="FieldLabel.TLabel").grid(
            row=1, column=2, sticky="w", padx=(0, 8), pady=4
        )
        self.value_entry = ttk.Entry(card, textvariable=self.value_var, font=("Consolas", 10))
        self.value_entry.grid(row=1, column=3, sticky="ew", pady=4)

        btn_bar = tk.Frame(card, bg=self._PALETTE["card"])
        btn_bar.grid(row=2, column=0, columnspan=4, sticky="ew", pady=(10, 8))

        self.set_btn = ttk.Button(
            btn_bar, text="SET", style="Primary.TButton", command=self.handle_set
        )
        self.set_btn.pack(side="left", padx=(0, 6))

        self.get_btn = ttk.Button(
            btn_bar, text="GET", style="Secondary.TButton", command=self.handle_get
        )
        self.get_btn.pack(side="left", padx=(0, 6))

        self.exists_btn = ttk.Button(
            btn_bar, text="EXISTS", style="Secondary.TButton", command=self.handle_exists
        )
        self.exists_btn.pack(side="left", padx=(0, 6))

        self.delete_btn = ttk.Button(
            btn_bar, text="DELETE", style="Danger.TButton", command=self.handle_delete
        )
        self.delete_btn.pack(side="left", padx=(0, 6))

        self.size_btn = ttk.Button(
            btn_bar, text="SIZE", style="Secondary.TButton", command=self.handle_size
        )
        self.size_btn.pack(side="left", padx=(0, 6))

        self.clear_btn = ttk.Button(
            btn_bar, text="CLEAR", style="Danger.TButton", command=self.handle_clear
        )
        self.clear_btn.pack(side="left", padx=(0, 6))

        self.keys_btn = ttk.Button(
            btn_bar, text="KEYS", style="Secondary.TButton", command=self.handle_keys
        )
        self.keys_btn.pack(side="left", padx=(0, 6))

        self.dump_btn = ttk.Button(
            btn_bar, text="DUMP", style="Secondary.TButton", command=self.handle_dump
        )
        self.dump_btn.pack(side="left", padx=(0, 6))

        self.exit_btn = ttk.Button(
            btn_bar, text="EXIT", style="Secondary.TButton", command=self.handle_exit
        )
        self.exit_btn.pack(side="right")

        self.help_btn = ttk.Button(
            btn_bar, text="HELP", style="Secondary.TButton", command=self.handle_help
        )
        self.help_btn.pack(side="right", padx=(0, 6))

        cmd_frame = tk.Frame(card, bg=self._PALETTE["card"])
        cmd_frame.grid(row=3, column=0, columnspan=4, sticky="ew", pady=(4, 0))
        cmd_frame.columnconfigure(1, weight=1)

        ttk.Label(cmd_frame, text="Quick Command:", style="FieldLabel.TLabel").grid(
            row=0, column=0, sticky="w", padx=(0, 8)
        )
        self.quick_cmd_entry = ttk.Entry(
            cmd_frame, textvariable=self.quick_cmd_var, font=("Consolas", 10)
        )
        self.quick_cmd_entry.grid(row=0, column=1, sticky="ew", padx=(0, 8))

        self.run_cmd_btn = ttk.Button(
            cmd_frame,
            text="Run Command",
            style="Primary.TButton",
            command=self.handle_quick_command,
        )
        self.run_cmd_btn.grid(row=0, column=2, sticky="e")

        ttk.Label(
            card,
            text='Tip: SET accepts empty values (e.g. SET flag ""). Empty keys ("") are invalid per hash_table.h.',
            style="Muted.TLabel",
        ).grid(row=4, column=0, columnspan=4, sticky="w", pady=(6, 0))

    def _build_result_card(self, parent: ttk.Frame) -> None:
        p = self._PALETTE
        card = self._make_card(parent, row=1, pady=(0, 10))
        card.columnconfigure(1, weight=1)

        top = tk.Frame(card, bg=p["card"])
        top.grid(row=0, column=0, columnspan=3, sticky="ew", pady=(0, 6))

        ttk.Label(top, text="Latest Response", style="CardTitle.TLabel").pack(side="left")

        self.copy_btn = ttk.Button(
            top,
            text="Copy Value",
            style="Secondary.TButton",
            command=self.handle_copy_value,
        )
        self.copy_btn.pack(side="right")

        self.result_pill = tk.Label(
            card,
            textvariable=self.result_status_var,
            bg=p["miss_bg"],
            fg=p["miss_fg"],
            font=("Segoe UI", 9, "bold"),
            padx=10,
            pady=4,
            width=12,
        )
        self.result_pill.grid(row=1, column=0, sticky="w", padx=(0, 10), pady=2)

        tk.Label(
            card,
            textvariable=self.result_message_var,
            bg=p["card"],
            fg=p["text"],
            font=("Segoe UI", 10),
            anchor="w",
        ).grid(row=1, column=1, columnspan=2, sticky="ew", pady=2)

        ttk.Label(card, text="Value:", style="FieldLabel.TLabel").grid(
            row=2, column=0, sticky="w", padx=(0, 10), pady=(6, 0)
        )
        self.result_value_label = tk.Label(
            card,
            textvariable=self.result_value_var,
            bg=p["code_bg"],
            fg=p["text"],
            font=("Consolas", 10),
            anchor="w",
            padx=8,
            pady=5,
            highlightbackground=p["border"],
            highlightthickness=1,
        )
        self.result_value_label.grid(row=2, column=1, columnspan=2, sticky="ew", pady=(6, 0))

    def _build_log_card(self, parent: ttk.Frame) -> None:
        p = self._PALETTE
        card = self._make_card(parent, row=2, pady=(0, 0))
        card.columnconfigure(0, weight=1)
        card.rowconfigure(1, weight=1)

        header = tk.Frame(card, bg=p["card"])
        header.grid(row=0, column=0, columnspan=2, sticky="ew", pady=(0, 6))

        ttk.Label(
            header,
            text="Session Activity Log (double-click a row to reuse its key)",
            style="CardTitle.TLabel",
        ).pack(side="left")

        self.clear_log_btn = ttk.Button(
            header,
            text="Clear UI Log",
            style="Secondary.TButton",
            command=self.clear_activity_log,
        )
        self.clear_log_btn.pack(side="right")

        columns = ("time", "command", "key", "status", "details")
        self.log_tree = ttk.Treeview(
            card, columns=columns, show="headings", style="Log.Treeview", height=8
        )
        self.log_tree.heading("time", text="Time")
        self.log_tree.heading("command", text="Command")
        self.log_tree.heading("key", text="Key")
        self.log_tree.heading("status", text="Status")
        self.log_tree.heading("details", text="Details")

        self.log_tree.column("time", width=85, anchor="center", stretch=False)
        self.log_tree.column("command", width=85, anchor="center", stretch=False)
        self.log_tree.column("key", width=150, anchor="w")
        self.log_tree.column("status", width=100, anchor="center", stretch=False)
        self.log_tree.column("details", width=360, anchor="w")

        scrollbar = ttk.Scrollbar(card, orient="vertical", command=self.log_tree.yview)
        self.log_tree.configure(yscrollcommand=scrollbar.set)

        self.log_tree.grid(row=1, column=0, sticky="nsew")
        scrollbar.grid(row=1, column=1, sticky="ns")
        self.log_tree.bind("<Double-1>", self._on_log_double_click)

    def _bind_shortcuts(self) -> None:
        self.key_entry.bind("<Return>", lambda _e: self.handle_get())
        self.value_entry.bind("<Return>", lambda _e: self.handle_set())
        self.quick_cmd_entry.bind("<Return>", lambda _e: self.handle_quick_command())
        self.root.bind("<F1>", lambda _e: self.handle_help())
        self.root.bind("<Control-l>", lambda _e: self.clear_activity_log())

    # ------------------------------------------------------------------
    # Status, validation, and logging helpers
    # ------------------------------------------------------------------

    def _refresh_backend_badge(self, error_text: Optional[str] = None) -> None:
        connected = False
        try:
            connected = bool(self.controller.is_connected())
        except Exception:
            connected = False

        if error_text or not connected:
            self.backend_status_var.set("Backend: Disconnected")
        elif self.is_mock:
            self.backend_status_var.set("Dev Mock Mode")
        else:
            self.backend_status_var.set("Connected: C Core Process")

    def _set_result(
        self,
        status: str,
        message: str,
        *,
        tone: str,
        value_display: str = "—",
        copyable_value: Optional[str] = None,
    ) -> None:
        p = self._PALETTE
        colors = {
            "ok": (p["ok_bg"], p["ok_fg"]),
            "warn": (p["warn_bg"], p["warn_fg"]),
            "error": (p["err_bg"], p["err_fg"]),
            "miss": (p["miss_bg"], p["miss_fg"]),
        }
        bg, fg = colors.get(tone, (p["miss_bg"], p["miss_fg"]))
        self.result_pill.configure(bg=bg, fg=fg)
        self.result_status_var.set(status)
        self.result_message_var.set(message)
        self.result_value_var.set(value_display)
        self._last_copyable_value = copyable_value

    def _append_log(self, command: str, key: str, status: str, details: str) -> None:
        now = datetime.now().strftime("%H:%M:%S")
        item_id = self.log_tree.insert(
            "", 0, values=(now, command, key or "—", status, details)
        )
        children = self.log_tree.get_children()
        if len(children) > 250:
            self.log_tree.delete(children[-1])
        self.log_tree.selection_set(item_id)

    def _validate_key(self, key: str, command: str) -> bool:
        if key == "":
            msg = f"{command} rejected: empty key (\"\") is invalid per hash_table.h."
            self._set_result("INVALID KEY", msg, tone="error")
            self._append_log(command, '""', "ERROR", msg)
            return False
        return True

    def _execute_backend(
        self,
        command: str,
        key: str,
        fn: Callable[[], ControllerResponse],
    ) -> Optional[ControllerResponse]:
        try:
            response = fn()
        except Exception as exc:
            err = f"{command} failed: {exc}"
            self._refresh_backend_badge(error_text=err)
            self._set_result("BACKEND ERROR", err, tone="error")
            self._append_log(command, key, "BACKEND ERR", str(exc))
            return None

        self._refresh_backend_badge()
        if response.size is not None:
            self.size_var.set(f"Entries: {response.size}")
        return response

    def _sync_size(self) -> None:
        try:
            res = self.controller.size()
            if res.ok and res.size is not None:
                self.size_var.set(f"Entries: {res.size}")
        except Exception:
            self._refresh_backend_badge(error_text="Failed to query SIZE")

    # ------------------------------------------------------------------
    # Action handlers
    # ------------------------------------------------------------------

    def handle_set(self, key_override: Optional[str] = None, value_override: Optional[str] = None) -> None:
        key = self.key_var.get() if key_override is None else key_override
        value = self.value_var.get() if value_override is None else value_override
        if not self._validate_key(key, "SET"):
            return

        res = self._execute_backend("SET", key, lambda: self.controller.set(key, value))
        if res is None:
            return

        if res.ok:
            shown = '"" (empty string)' if value == "" else value
            self._set_result(
                "STORED",
                res.message,
                tone="ok",
                value_display=shown,
                copyable_value=value,
            )
            self._append_log("SET", key, "OK", f"value={shown}")
            if res.size is None:
                self._sync_size()
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("SET", key, "ERROR", res.message)

    def handle_get(self, key_override: Optional[str] = None) -> None:
        key = self.key_var.get() if key_override is None else key_override
        if not self._validate_key(key, "GET"):
            return

        res = self._execute_backend("GET", key, lambda: self.controller.get(key))
        if res is None:
            return

        if res.ok and res.value is not None:
            shown = '"" (empty string)' if res.value == "" else res.value
            self._set_result(
                "FOUND",
                res.message,
                tone="ok",
                value_display=shown,
                copyable_value=res.value,
            )
            self._append_log("GET", key, "FOUND", f"value={shown}")
        elif res.ok and res.value is None:
            self._set_result(
                "NOT FOUND",
                res.message,
                tone="miss",
                value_display="NULL (key not found)",
            )
            self._append_log("GET", key, "NOT FOUND", res.message)
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("GET", key, "ERROR", res.message)

    def handle_exists(self, key_override: Optional[str] = None) -> None:
        key = self.key_var.get() if key_override is None else key_override
        if not self._validate_key(key, "EXISTS"):
            return

        res = self._execute_backend("EXISTS", key, lambda: self.controller.exists(key))
        if res is None:
            return

        if res.ok:
            present = bool(res.exists)
            status = "EXISTS (1)" if present else "ABSENT (0)"
            tone = "ok" if present else "miss"
            self._set_result(status, res.message, tone=tone)
            self._append_log("EXISTS", key, "1" if present else "0", res.message)
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("EXISTS", key, "ERROR", res.message)

    def handle_delete(self, key_override: Optional[str] = None) -> None:
        key = self.key_var.get() if key_override is None else key_override
        if not self._validate_key(key, "DELETE"):
            return

        res = self._execute_backend("DELETE", key, lambda: self.controller.delete(key))
        if res is None:
            return

        if res.ok:
            removed = bool(res.deleted)
            status = "DELETED" if removed else "NOT FOUND"
            tone = "ok" if removed else "miss"
            self._set_result(status, res.message, tone=tone)
            self._append_log("DELETE", key, status, res.message)
            if res.size is None:
                self._sync_size()
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("DELETE", key, "ERROR", res.message)

    def handle_size(self, *, silent_log: bool = False) -> None:
        res = self._execute_backend("SIZE", "", self.controller.size)
        if res is None:
            return

        if res.ok and res.size is not None:
            self.size_var.set(f"Entries: {res.size}")
            if not silent_log:
                self._set_result("SIZE", res.message, tone="ok", value_display=str(res.size))
                self._append_log("SIZE", "—", "OK", f"size={res.size}")
        else:
            self._set_result("ERROR", res.message, tone="error")
            if not silent_log:
                self._append_log("SIZE", "—", "ERROR", res.message)

    def handle_clear(self) -> None:
        if self._confirm_clear is not None:
            confirmed = self._confirm_clear()
        else:
            confirmed = messagebox.askyesno(
                "Confirm CLEAR",
                "Remove all entries from the in-memory hash table?",
                parent=self.root,
            )
        if not confirmed:
            self._set_result("CANCELLED", "CLEAR cancelled by user.", tone="warn")
            return

        res = self._execute_backend("CLEAR", "", self.controller.clear)
        if res is None:
            return

        if res.ok:
            if res.size is None:
                self.size_var.set("Entries: 0")
            self._set_result("CLEARED", res.message, tone="ok")
            self._append_log("CLEAR", "—", "OK", res.message)
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("CLEAR", "—", "ERROR", res.message)

    def handle_keys(self) -> None:
        res = self._execute_backend("KEYS", "", self.controller.keys)
        if res is None:
            return

        if res.ok:
            keys = res.keys if res.keys is not None else []
            if keys:
                details = ", ".join(keys)
                self._set_result(
                    "KEYS",
                    f"{len(keys)} entr{'y' if len(keys) == 1 else 'ies'} found.",
                    tone="ok",
                    value_display=details,
                    copyable_value=details,
                )
                self._append_log("KEYS", "—", "OK", details)
            else:
                self._set_result(
                    "KEYS",
                    "The table is empty.",
                    tone="ok",
                    value_display="—",
                )
                self._append_log("KEYS", "—", "OK", "empty table")
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("KEYS", "—", "ERROR", res.message)

    def handle_dump(self) -> None:
        res = self._execute_backend("DUMP", "", self.controller.dump)
        if res is None:
            return

        if res.ok:
            entries = res.entries if res.entries is not None else {}
            if entries:
                lines = []
                for k, v in entries.items():
                    shown = '"" (empty string)' if v == "" else v
                    lines.append(f"{k} : {shown}")
                details = "\n".join(lines)
                self._set_result(
                    "DUMP",
                    f"{len(entries)} entr{'y' if len(entries) == 1 else 'ies'} dumped.",
                    tone="ok",
                    value_display=details,
                    copyable_value=details,
                )
                self._append_log("DUMP", "—", "OK", details)
            else:
                self._set_result(
                    "DUMP",
                    "The table is empty.",
                    tone="ok",
                    value_display="—",
                )
                self._append_log("DUMP", "—", "OK", "empty table")
        else:
            self._set_result("ERROR", res.message, tone="error")
            self._append_log("DUMP", "—", "ERROR", res.message)

    def handle_quick_command(self) -> None:
        raw = self.quick_cmd_var.get()
        try:
            cmd, args = parse_cli_command(raw)
        except ValueError as exc:
            self._set_result("SYNTAX ERROR", str(exc), tone="error")
            self._append_log("CMD", "—", "SYNTAX ERR", str(exc))
            return

        if cmd == "SET":
            self.key_var.set(args[0])
            self.value_var.set(args[1])
            self.handle_set(key_override=args[0], value_override=args[1])
        elif cmd == "GET":
            self.key_var.set(args[0])
            self.handle_get(key_override=args[0])
        elif cmd == "EXISTS":
            self.key_var.set(args[0])
            self.handle_exists(key_override=args[0])
        elif cmd == "DELETE":
            self.key_var.set(args[0])
            self.handle_delete(key_override=args[0])
        elif cmd == "SIZE":
            self.handle_size()
        elif cmd == "CLEAR":
            self.handle_clear()
        elif cmd == "KEYS":
            self.handle_keys()
        elif cmd == "DUMP":
            self.handle_dump()
        elif cmd == "HELP":
            self.handle_help()
        elif cmd == "EXIT":
            self.handle_exit()

    def handle_copy_value(self) -> None:
        if self._last_copyable_value is None:
            self._set_result("NO VALUE", "No returned value to copy yet.", tone="warn")
            return
        self.root.clipboard_clear()
        self.root.clipboard_append(self._last_copyable_value)
        self._set_result(
            "COPIED",
            "Latest value copied to clipboard.",
            tone="ok",
            value_display=(
                '"" (empty string)'
                if self._last_copyable_value == ""
                else self._last_copyable_value
            ),
            copyable_value=self._last_copyable_value,
        )

    def clear_activity_log(self) -> None:
        for item in self.log_tree.get_children():
            self.log_tree.delete(item)

    def _on_log_double_click(self, _event: tk.Event) -> None:
        selected = self.log_tree.selection()
        if not selected:
            return
        values = self.log_tree.item(selected[0], "values")
        if len(values) >= 3 and values[2] not in ("", "—", '""'):
            self.key_var.set(values[2])
            self.key_entry.focus_set()

    def handle_help(self) -> None:
        help_text = (
            "Supported Operations (mapped to hash_table.h):\n\n"
            "  SET key value   Insert or update a key (empty value \"\" allowed)\n"
            "  GET key         Fetch value or report NULL (not found)\n"
            "  EXISTS key      Check presence (1 = present, 0 = absent)\n"
            "  DELETE key      Remove entry if present\n"
            "  KEYS            List all keys currently stored\n"
            "  DUMP            Dump all key/value pairs currently stored\n"
            "  SIZE            Show number of entries currently stored\n"
            "  CLEAR           Remove all entries (asks for confirmation)\n"
            "  HELP            Show this help dialog (F1)\n"
            "  EXIT            Close backend process and exit\n\n"
            "Contract rules:\n"
            "  • Empty keys (\"\") are invalid and rejected.\n"
            "  • Empty values (\"\") are valid and stored normally.\n"
            "  • Shortcuts: Enter in Key = GET, Enter in Value = SET, Ctrl+L = Clear UI Log."
        )
        messagebox.showinfo("Key-Value Store Help", help_text, parent=self.root)

    def handle_exit(self) -> None:
        if self._closed:
            return
        self._closed = True
        try:
            self.controller.close()
        except Exception:
            pass
        try:
            self.root.destroy()
        except tk.TclError:
            pass
