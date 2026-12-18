"""Automated Tkinter frontend tests for Member 6 (`member6/ui.py` & `app.py`)."""

from __future__ import annotations

from pathlib import Path
import sys
import tkinter as tk
import unittest

MEMBER6_DIR = Path(__file__).resolve().parent
if str(MEMBER6_DIR) not in sys.path:
    sys.path.insert(0, str(MEMBER6_DIR))

from app import DevMockController, Member7ControllerAdapter, load_controller  # noqa: E402
from ui import ControllerResponse, KVStoreUI, parse_cli_command  # noqa: E402


class BrokenController:
    """Test double that simulates a crashed or disconnected C backend."""

    def __init__(self) -> None:
        self.closed = False

    def set(self, key: str, value: str) -> ControllerResponse:
        raise RuntimeError("C core process exited unexpectedly")

    def get(self, key: str) -> ControllerResponse:
        raise RuntimeError("Pipe closed")

    def exists(self, key: str) -> ControllerResponse:
        raise RuntimeError("Timeout waiting for response")

    def delete(self, key: str) -> ControllerResponse:
        raise RuntimeError("Pipe closed")

    def size(self) -> ControllerResponse:
        return ControllerResponse(ok=True, command="SIZE", message="ok", size=0)

    def keys(self) -> ControllerResponse:
        raise RuntimeError("Pipe closed")

    def dump(self) -> ControllerResponse:
        raise RuntimeError("Pipe closed")

    def clear(self) -> ControllerResponse:
        raise RuntimeError("Pipe closed")

    def is_connected(self) -> bool:
        return False

    def close(self) -> None:
        self.closed = True


class ParseCliCommandTests(unittest.TestCase):
    def test_parse_set_with_spaces_and_empty_value(self) -> None:
        self.assertEqual(
            parse_cli_command("SET greeting hello world"),
            ("SET", ("greeting", "hello world")),
        )
        self.assertEqual(parse_cli_command('set empty ""'), ("SET", ("empty", "")))
        self.assertEqual(parse_cli_command("SET bare"), ("SET", ("bare", "")))
        self.assertEqual(
            parse_cli_command('SET "my key" "my value"'),
            ("SET", ("my key", "my value")),
        )

    def test_parse_single_key_and_zero_arg_commands(self) -> None:
        self.assertEqual(parse_cli_command("get alpha"), ("GET", ("alpha",)))
        self.assertEqual(parse_cli_command("exists alpha"), ("EXISTS", ("alpha",)))
        self.assertEqual(parse_cli_command("del alpha"), ("DELETE", ("alpha",)))
        self.assertEqual(parse_cli_command("size"), ("SIZE", ()))
        self.assertEqual(parse_cli_command("clear"), ("CLEAR", ()))
        self.assertEqual(parse_cli_command("keys"), ("KEYS", ()))
        self.assertEqual(parse_cli_command("help"), ("HELP", ()))
        self.assertEqual(parse_cli_command("quit"), ("EXIT", ()))

    def test_parse_invalid_commands_raise_value_error(self) -> None:
        for bad in ("", "   ", "GET", "SIZE extra", "KEYS extra", "NOOP x", "GET a b"):
            with self.assertRaises(ValueError):
                parse_cli_command(bad)


class KVStoreUITests(unittest.TestCase):
    def setUp(self) -> None:
        self.root = tk.Tk()
        self.root.withdraw()
        self.controller = DevMockController()
        self.clear_confirmed = True
        self.ui = KVStoreUI(
            self.root,
            self.controller,
            is_mock=True,
            confirm_clear=lambda: self.clear_confirmed,
        )

    def tearDown(self) -> None:
        if not self.ui._closed:
            self.ui.handle_exit()

    def test_icon_asset_loads(self) -> None:
        icon_file = MEMBER6_DIR / "assets" / "app_icon.png"
        self.assertTrue(icon_file.is_file())
        self.assertIsNotNone(self.ui._icon_image)

    def test_crud_flow_and_duplicate_update(self) -> None:
        self.ui.key_var.set("lang")
        self.ui.value_var.set("C11")
        self.ui.handle_set()
        self.assertEqual(self.ui.result_status_var.get(), "STORED")
        self.assertEqual(self.ui.size_var.get(), "Entries: 1")

        # Duplicate key updates value without incrementing size.
        self.ui.value_var.set("C11 + Python")
        self.ui.handle_set()
        self.assertEqual(self.ui.size_var.get(), "Entries: 1")

        self.ui.handle_get()
        self.assertEqual(self.ui.result_status_var.get(), "FOUND")
        self.assertEqual(self.ui.result_value_var.get(), "C11 + Python")

        self.ui.handle_exists()
        self.assertEqual(self.ui.result_status_var.get(), "EXISTS (1)")

        self.ui.handle_delete()
        self.assertEqual(self.ui.result_status_var.get(), "DELETED")
        self.assertEqual(self.ui.size_var.get(), "Entries: 0")

        self.ui.handle_get()
        self.assertEqual(self.ui.result_status_var.get(), "NOT FOUND")
        self.assertEqual(self.ui.result_value_var.get(), "NULL (key not found)")

        self.ui.handle_exists()
        self.assertEqual(self.ui.result_status_var.get(), "ABSENT (0)")

    def test_keys_ui(self) -> None:
        # Empty table: KEYS returns empty
        self.ui.handle_keys()
        self.assertEqual(self.ui.result_status_var.get(), "KEYS")
        self.assertEqual(self.ui.result_message_var.get(), "The table is empty.")

        # Insert keys via quick command
        self.ui.quick_cmd_var.set("SET name Omar")
        self.ui.handle_quick_command()
        self.ui.quick_cmd_var.set("SET age 20")
        self.ui.handle_quick_command()
        self.ui.quick_cmd_var.set("SET city Cairo")
        self.ui.handle_quick_command()

        # KEYS should show all 3 keys
        self.ui.handle_keys()
        self.assertEqual(self.ui.result_status_var.get(), "KEYS")
        self.assertEqual(self.ui.size_var.get(), "Entries: 3")
        self.assertIn("name", self.ui.result_value_var.get())
        self.assertIn("age", self.ui.result_value_var.get())
        self.assertIn("city", self.ui.result_value_var.get())

        # Delete one key
        self.ui.key_var.set("name")
        self.ui.handle_delete()
        self.ui.handle_keys()
        self.assertEqual(self.ui.size_var.get(), "Entries: 2")
        message = self.ui.result_value_var.get()
        self.assertNotIn("name", message)
        self.assertIn("age", message)
        self.assertIn("city", message)

        # Clear all
        self.clear_confirmed = True
        self.ui.quick_cmd_var.set("CLEAR")
        self.ui.handle_quick_command()
        self.ui.handle_keys()
        self.assertEqual(self.ui.size_var.get(), "Entries: 0")
        self.assertEqual(self.ui.result_message_var.get(), "The table is empty.")

    def test_empty_key_rejected_and_empty_value_supported(self) -> None:
        self.ui.key_var.set("")
        self.ui.value_var.set("ignored")
        self.ui.handle_set()
        self.assertEqual(self.ui.result_status_var.get(), "INVALID KEY")
        self.assertEqual(self.ui.size_var.get(), "Entries: 0")

        self.ui.key_var.set("blank_val")
        self.ui.value_var.set("")
        self.ui.handle_set()
        self.assertEqual(self.ui.result_status_var.get(), "STORED")
        self.assertEqual(self.ui.result_value_var.get(), '"" (empty string)')

        self.ui.handle_get()
        self.assertEqual(self.ui.result_status_var.get(), "FOUND")
        self.assertEqual(self.ui.result_value_var.get(), '"" (empty string)')

    def test_quick_command_bar_and_clear(self) -> None:
        self.ui.quick_cmd_var.set("SET greeting hello world")
        self.ui.handle_quick_command()
        self.assertEqual(self.ui.result_status_var.get(), "STORED")
        self.assertEqual(self.ui.size_var.get(), "Entries: 1")

        self.ui.quick_cmd_var.set('SET flag ""')
        self.ui.handle_quick_command()
        self.assertEqual(self.ui.size_var.get(), "Entries: 2")

        self.ui.quick_cmd_var.set("GET greeting")
        self.ui.handle_quick_command()
        self.assertEqual(self.ui.result_value_var.get(), "hello world")

        self.clear_confirmed = False
        self.ui.quick_cmd_var.set("CLEAR")
        self.ui.handle_quick_command()
        self.assertEqual(self.ui.result_status_var.get(), "CANCELLED")
        self.assertEqual(self.ui.size_var.get(), "Entries: 2")

        self.clear_confirmed = True
        self.ui.handle_quick_command()
        self.assertEqual(self.ui.result_status_var.get(), "CLEARED")
        self.assertEqual(self.ui.size_var.get(), "Entries: 0")

    def test_shutdown_closes_controller(self) -> None:
        self.assertTrue(self.controller.is_connected())
        self.ui.handle_exit()
        self.assertFalse(self.controller.is_connected())


class ErrorResilienceAndWiringTests(unittest.TestCase):
    def test_broken_controller_handled_without_crash(self) -> None:
        root = tk.Tk()
        root.withdraw()
        broken = BrokenController()
        ui = KVStoreUI(root, broken, is_mock=False, confirm_clear=lambda: True)
        try:
            ui.key_var.set("k")
            ui.value_var.set("v")
            ui.handle_set()
            self.assertEqual(ui.result_status_var.get(), "BACKEND ERROR")
            self.assertEqual(ui.backend_status_var.get(), "Backend: Disconnected")
        finally:
            ui.handle_exit()
        self.assertTrue(broken.closed)

    def test_load_controller_falls_back_to_mock_and_strict_live_errors(self) -> None:
        # Member 7's backend is now integrated, so the default is the live
        # controller (not the development mock).
        ctrl, is_mock = load_controller()
        self.assertFalse(is_mock)
        ctrl.close()

        # The mock is still available on request.
        mock, is_mock = load_controller(use_mock=True)
        self.assertTrue(is_mock)
        mock.close()

        # strict_live no longer errors because Member 7's controller exists.
        live, is_mock = load_controller(strict_live=True)
        self.assertFalse(is_mock)
        live.close()

        # Requesting both mock and strict live is still invalid.
        with self.assertRaises(ValueError):
            load_controller(use_mock=True, strict_live=True)

    def test_member7_dict_adapter_normalizes_responses(self) -> None:
        class DictBackend:
            def set(self, k: str, v: str) -> dict:
                return {"success": True, "message": f"set {k}", "size": 1}

            def get(self, k: str) -> dict:
                return {"ok": True, "message": "found", "value": "val", "size": 1}

            def exists(self, k: str) -> dict:
                return {"ok": True, "message": "exists", "exists": True, "size": 1}

            def delete(self, k: str) -> dict:
                return {"ok": True, "message": "deleted", "deleted": True, "size": 0}

            def size(self) -> dict:
                return {"ok": True, "message": "size", "size": 0}

            def clear(self) -> dict:
                return {"ok": True, "message": "cleared", "size": 0}

            def keys(self) -> dict:
                return {"ok": True, "command": "KEYS", "keys": ["a", "b"], "size": 2}

        adapter = Member7ControllerAdapter(DictBackend())
        self.assertTrue(adapter.set("a", "b").ok)
        self.assertEqual(adapter.get("a").value, "val")
        self.assertTrue(adapter.exists("a").exists)
        self.assertTrue(adapter.delete("a").deleted)
        self.assertEqual(adapter.size().size, 0)
        self.assertTrue(adapter.clear().ok)
        self.assertTrue(adapter.is_connected())
        keys_resp = adapter.keys()
        self.assertTrue(keys_resp.ok)
        self.assertEqual(keys_resp.keys, ["a", "b"])


if __name__ == "__main__":
    unittest.main()
