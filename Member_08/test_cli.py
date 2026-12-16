"""Member 8 process-level tests for the supplied Member 5 CLI."""
from __future__ import annotations

import argparse
import subprocess
import sys
import unittest
from pathlib import Path


def run_cli(executable: str, commands: list[str], timeout: float = 10.0):
    payload = "\n".join(commands) + "\n"
    return subprocess.run(
        [executable, "--no-prompt"],
        input=payload,
        text=True,
        capture_output=True,
        timeout=timeout,
        check=False,
    )


class KeyValueCLITests(unittest.TestCase):
    executable = ""

    def run_commands(self, *commands: str, timeout: float = 10.0):
        result = run_cli(self.executable, list(commands), timeout)
        self.assertEqual(
            result.returncode, 0,
            msg=f"CLI exit code {result.returncode}\nSTDOUT:\n{result.stdout}\nSTDERR:\n{result.stderr}",
        )
        return result.stdout.splitlines()

    def test_set_get_and_update(self):
        lines = self.run_commands(
            "SET name Omar", "GET name", "SET name Ahmed", "GET name", "EXIT"
        )
        self.assertEqual(lines, ["OK", "VALUE Omar", "OK", "VALUE Ahmed", "BYE"])

    def test_missing_key_and_exists(self):
        lines = self.run_commands(
            "GET absent", "EXISTS absent", "SET present yes",
            "EXISTS present", "EXIT"
        )
        self.assertEqual(lines, ["NOT_FOUND", "0", "OK", "1", "BYE"])

    def test_delete(self):
        lines = self.run_commands(
            "SET item value", "DELETE item", "GET item", "DELETE item", "EXIT"
        )
        self.assertEqual(lines, ["OK", "DELETED", "NOT_FOUND", "NOT_FOUND", "BYE"])

    def test_del_alias(self):
        lines = self.run_commands(
            "SET item value", "DEL item", "GET item", "del missing", "EXIT"
        )
        self.assertEqual(lines, ["OK", "DELETED", "NOT_FOUND", "NOT_FOUND", "BYE"])

    def test_size_and_clear(self):
        lines = self.run_commands(
            "SIZE", "SET a 1", "SET b 2", "SIZE", "CLEAR", "SIZE", "EXIT"
        )
        self.assertEqual(lines, ["0", "OK", "OK", "2", "OK", "0", "BYE"])

    def test_multiword_and_empty_values(self):
        lines = self.run_commands(
            "SET greeting hello world", "GET greeting",
            'SET empty ""', "GET empty", "EXIT"
        )
        self.assertEqual(
            lines, ["OK", "VALUE hello world", "OK", "VALUE ", "BYE"]
        )

    def test_duplicate_set_updates_existing_key(self):
        lines = self.run_commands(
            "SET key first", "SET key second", "SIZE", "GET key", "EXIT"
        )
        self.assertEqual(lines, ["OK", "OK", "1", "VALUE second", "BYE"])

    def test_invalid_and_unknown_commands(self):
        lines = self.run_commands("GET", "SET onlykey", "HELLO", "EXIT")
        self.assertEqual(
            lines,
            [
                "ERROR wrong arguments, type HELP",
                "ERROR wrong arguments, type HELP",
                "ERROR unknown command, type HELP",
                "BYE",
            ],
        )

    def test_commands_are_case_insensitive(self):
        lines = self.run_commands("set color blue", "get color", "exit")
        self.assertEqual(lines, ["OK", "VALUE blue", "BYE"])

    def test_many_keys_round_trip(self):
        commands = []
        expected = []
        count = 1000
        for i in range(count):
            commands.append(f"SET key{i} value{i}")
        for i in range(count):
            commands.append(f"GET key{i}")
            expected.append(f"VALUE value{i}")
        commands.append("EXIT")
        lines = self.run_commands(*commands, timeout=30.0)
        self.assertEqual(lines[:count], ["OK"] * count)
        self.assertEqual(lines[count:2 * count], expected)
        self.assertEqual(lines[-1], "BYE")

    def test_keys(self):
        # KEYS on empty table: no output lines
        lines = self.run_commands("KEYS", "EXIT")
        self.assertEqual(lines, ["BYE"])

        # Insert keys, then KEYS lists them
        lines = self.run_commands(
            "SET name Omar", "SET age 20", "SET city Cairo",
            "KEYS", "EXIT"
        )
        self.assertEqual(lines[:3], ["OK", "OK", "OK"])
        key_lines = lines[3:6]
        self.assertEqual(len(key_lines), 3)
        self.assertIn("name", key_lines)
        self.assertIn("age", key_lines)
        self.assertIn("city", key_lines)
        self.assertEqual(lines[6], "BYE")

        # DELETE one key, KEYS lists remaining 2
        lines = self.run_commands(
            "SET name Omar", "SET age 20", "SET city Cairo",
            "DELETE name", "KEYS", "EXIT"
        )
        self.assertEqual(lines[:3], ["OK", "OK", "OK"])
        self.assertEqual(lines[3], "DELETED")
        key_lines = lines[4:6]
        self.assertEqual(len(key_lines), 2)
        self.assertNotIn("name", key_lines)
        self.assertIn("age", key_lines)
        self.assertIn("city", key_lines)
        self.assertEqual(lines[6], "BYE")

        # CLEAR all, KEYS produces no output
        lines = self.run_commands(
            "SET name Omar", "CLEAR", "KEYS", "EXIT"
        )
        self.assertEqual(lines, ["OK", "OK", "BYE"])


def main():
    parser = argparse.ArgumentParser(description="Test the compiled in-memory KV CLI.")
    parser.add_argument("executable", help="Path to kvstore or kvstore.exe")
    args = parser.parse_args()
    executable = str(Path(args.executable).resolve())
    if not Path(executable).is_file():
        parser.error(f"Executable not found: {executable}")
    KeyValueCLITests.executable = executable
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(KeyValueCLITests)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
