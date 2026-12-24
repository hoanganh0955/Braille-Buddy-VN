"""Tests for the offline parts of the read-only flash backup workflow."""

import argparse
import importlib.util
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


MODULE_PATH = Path(__file__).resolve().parents[1] / "tools" / "backup_flash_readonly.py"
SPEC = importlib.util.spec_from_file_location("flash_backup", MODULE_PATH)
flash_backup = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(flash_backup)


class FlashBackupTests(unittest.TestCase):
    def test_ranges_reject_overlap_and_changed_data(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            first = directory / "one.bin"
            second = directory / "two.bin"
            first.write_bytes(b"A" * 4096)
            second.write_bytes(b"B" * 4096)
            state = {"chunks": [
                {"offset": 0, "length": 4096, "file": first.name,
                 "sha256": flash_backup.digest(first)},
                {"offset": 2048, "length": 4096, "file": second.name,
                 "sha256": flash_backup.digest(second)},
            ]}
            with self.assertRaisesRegex(ValueError, "Overlapping"):
                flash_backup.ranges(state, directory)
            state["chunks"][1]["offset"] = 4096
            self.assertTrue(flash_backup.covered(flash_backup.ranges(state, directory), 0, 8192))
            second.write_bytes(b"C" * 4096)
            with self.assertRaisesRegex(ValueError, "changed"):
                flash_backup.ranges(state, directory)

    def test_read_accepts_exact_size_and_expected_mac(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            args = argparse.Namespace(port="COM_TEST", baud=115200, timeout=10,
                                      expected_mac="9c:13:9e:aa:ee:14")
            state = {"attempts": []}

            def fake_run(command, **_kwargs):
                Path(command[-1]).write_bytes(b"Q" * 4096)
                return subprocess.CompletedProcess(command, 0,
                                                   stdout="MAC: 9c:13:9e:aa:ee:14\n", stderr="")

            with patch.object(flash_backup.subprocess, "run", side_effect=fake_run):
                item = flash_backup.read(Path("esptool.exe"), args, directory, state, 0x9000, 4096)
            self.assertEqual(item["length"], 4096)
            self.assertEqual(item["sha256"], flash_backup.digest(directory / item["file"]))
            self.assertEqual(len(state["attempts"]), 1)

    def test_read_rejects_wrong_mac_and_bounds_retries(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            args = argparse.Namespace(port="COM_TEST", baud=115200, timeout=10,
                                      expected_mac="9c:13:9e:aa:ee:14")
            state = {"attempts": []}

            def fake_run(command, **_kwargs):
                Path(command[-1]).write_bytes(b"Q" * 4096)
                return subprocess.CompletedProcess(command, 0,
                                                   stdout="MAC: 00:00:00:00:00:00\n", stderr="")

            with patch.object(flash_backup.subprocess, "run", side_effect=fake_run):
                self.assertIsNone(flash_backup.read(Path("esptool.exe"), args, directory,
                                                    state, 0x9000, 4096))
            self.assertEqual(len(state["attempts"]), 4)
            self.assertFalse(list(directory.glob("*.bin")))


if __name__ == "__main__":
    unittest.main()
