"""Bonus DUMP feature tests — process-level tests against the CLI executable."""

from __future__ import annotations

import argparse
import subprocess
import sys
import unittest
from pathlib import Path


def run_cli(executable: str, commands: list[str], timeout: float = 10.0):
    """Run the CLI with the given commands and return the CompletedProcess."""
    payload = "\n".join(commands) + "\n"
    return subprocess.run(
        [executable, "--no-prompt"],
        input=payload,
        text=True,
        capture_output=True,
        timeout=timeout,
        check=False,
    )


class DumpCLITests(unittest.TestCase):
    executable = ""

    def run_commands(self, *commands: str, timeout: float = 10.0):
        result = run_cli(self.executable, list(commands), timeout)
        self.assertEqual(
            result.returncode,
            0,
            msg=f"CLI exit code {result.returncode}\n"
                f"STDOUT:\n{result.stdout}\nSTDERR:\n{result.stderr}",
        )
        return result.stdout

    def test_dump_empty_store(self):
        """DUMP on an empty store should show 'The table is empty.'"""
        output = self.run_commands("DUMP", "EXIT")
        self.assertIn("=== STORE DUMP ===", output)
        self.assertIn("The table is empty.", output)
        self.assertIn("Total Entries: 0", output)
        self.assertIn("BYE", output)

    def test_dump_multiple_entries(self):
        """DUMP after inserting multiple entries should show all key/value pairs."""
        output = self.run_commands(
            "SET name Loay", "SET age 20", "SET city Cairo",
            "DUMP", "EXIT"
        )
        self.assertIn("OK\nOK\nOK", output)
        self.assertIn("=== STORE DUMP ===", output)
        text = output
        self.assertIn("name", text)
        self.assertIn("Loay", text)
        self.assertIn("age", text)
        self.assertIn("20", text)
        self.assertIn("city", text)
        self.assertIn("Cairo", text)
        self.assertIn("Total Entries: 3", output)
        self.assertIn("BYE", output)

    def test_dump_after_update(self):
        """DUMP after updating a key should show the updated value."""
        output = self.run_commands(
            "SET name Loay", "SET name Ahmed", "DUMP", "EXIT"
        )
        self.assertIn("OK\nOK", output)
        self.assertIn("Ahmed", output)
        self.assertNotIn("Loay", output)
        self.assertIn("BYE", output)

    def test_dump_after_delete(self):
        """DUMP after deleting a key should not show the deleted key."""
        output = self.run_commands(
            "SET name Loay", "SET city Cairo",
            "DELETE name", "DUMP", "EXIT"
        )
        self.assertIn("DELETED", output)
        self.assertNotIn("name", output.split("DELETED")[1])
        self.assertIn("city", output)
        self.assertIn("Cairo", output)
        self.assertIn("BYE", output)

    def test_dump_empty_value(self):
        """DUMP with an empty string value should show the key with empty value."""
        output = self.run_commands(
            "SET empty \"\"", "DUMP", "EXIT"
        )
        self.assertIn("OK", output)
        self.assertIn("empty", output)
        self.assertIn("BYE", output)

    def test_dump_case_insensitive(self):
        """DUMP command should be case-insensitive."""
        output = self.run_commands(
            "SET key value", "dUmP", "EXIT"
        )
        self.assertIn("OK", output)
        self.assertIn("=== STORE DUMP ===", output)
        self.assertIn("key", output)
        self.assertIn("value", output)
        self.assertIn("BYE", output)

    def test_dump_does_not_modify_store(self):
        """DUMP should not modify the store — SIZE should be unchanged after."""
        output = self.run_commands(
            "SET a 1", "SET b 2", "DUMP", "SIZE", "EXIT"
        )
        self.assertIn("OK\nOK", output)
        self.assertIn("Total Entries: 2", output)
        self.assertIn("2", output)
        self.assertIn("BYE", output)


def main():
    parser = argparse.ArgumentParser(description="Test the DUMP feature.")
    parser.add_argument("executable", help="Path to kvstore or kvstore.exe")
    args = parser.parse_args()
    executable = str(Path(args.executable).resolve())
    if not Path(executable).is_file():
        parser.error(f"Executable not found: {executable}")
    DumpCLITests.executable = executable
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(DumpCLITests)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
