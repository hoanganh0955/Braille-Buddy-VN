import json
import re
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MASTER = (ROOT / "firmware/BrailleBuddyVN/BrailleBuddyVN.ino").read_text(encoding="utf-8")
DISPLAY = (ROOT / "firmware/DisplayManager.h").read_text(encoding="utf-8")


class MasterRecoveryContractTests(unittest.TestCase):
    def test_storage_that_appears_after_boot_reloads_catalog(self):
        block = MASTER[MASTER.index("if (mounted && !storageReady)"):]
        block = block[:block.index("storageReady=mounted;")]
        self.assertIn("catalog.begin(storage)", block)
        self.assertIn("offline.clearError()", block)
        self.assertIn("playLoginPrompt()", block)

    def test_missing_storage_is_not_a_permanent_error(self):
        self.assertNotIn("if (!storage.begin(now)) systemError=true", MASTER)
        self.assertNotIn("if (!catalog.begin(storage)) systemError=true", MASTER)
        self.assertIn("!storageReady || !catalog.ready()", MASTER)

    def test_display_probes_before_redraw_and_retries(self):
        update = DISPLAY[DISPLAY.index("void update("):DISPLAY.index("void showHardwareTest")]
        self.assertLess(update.index("if (!present())"), update.index("display_.clearDisplay()"))
        self.assertIn("if (!ready_) begin();", update)

    def test_diagnostics_do_not_print_pin_material(self):
        for secret in ("digits_", "chord", "salt", "password", "token"):
            for line in MASTER.splitlines():
                if "Serial.print" in line:
                    self.assertNotIn(secret, line)

    def test_submit_is_never_ignored_silently(self):
        source = (ROOT / "firmware/OfflineController.h").read_text(encoding="utf-8")
        for name, result, replay in (("answerStudy", "StudyResult", "presentStudy()"),
                                     ("answerPractice", "PracticeResult", "replayPractice()")):
            body = source[source.index(f"void {name}("):]
            body = body[:body.index("\n  }\n")]
            self.assertTrue("/audio/system/no_content.wav" in body or "practiceUnavailable()" in body)
            self.assertIn("/audio/feedback/invalid_cell.wav", body)
            early = body[body.index(f"{result}::NeedAudio"):]
            self.assertIn(replay, early[:120])

    def test_every_prompt_in_firmware_is_in_the_sd_package(self):
        package = ROOT / "sdcard_gtts_dev_v5"
        files = {row["path"] for row in json.loads(
            (package / "manifest.json").read_text(encoding="utf-8"))["files"]}
        used = set()
        for source in (ROOT / "firmware").rglob("*"):
            if source.suffix in (".h", ".ino"):
                used |= set(re.findall(r'"(/audio/[^"]+\.wav)"', source.read_text(encoding="utf-8")))
        self.assertGreater(len(used), 20)
        expanded = {path.replace("%02u", f"{n:02d}") for path in used for n in range(1, 7)}
        self.assertEqual(expanded - files, set())
        policy = (ROOT / "firmware/ResourcePolicy.h").read_text(encoding="utf-8")
        limit = int(re.search(r"maxManifestBytes=(\d+)UL", policy).group(1))
        self.assertLessEqual((package / "manifest.json").stat().st_size, limit)

    def test_reset_erases_private_data_before_the_pin(self):
        body = MASTER[MASTER.index("static void resetForgottenPin"):]
        body = body[:body.index("\n}\n")]
        self.assertNotIn("wifi.", body)  # the owner wants Wi-Fi to survive a PIN reset
        self.assertLess(body.index("backendProfile.forget()"), body.index("authentication.resetPin()"))
        self.assertNotIn("progress", body)
        self.assertIn("restartPending=true", body)

    def test_practice_does_not_read_the_answer(self):
        source = (ROOT / "firmware/OfflineController.h").read_text(encoding="utf-8")
        body = source[source.index("void replayPractice("):]
        self.assertIn("enqueue(item->audioPath,AudioPriority::Prompt,true)", body[:body.index("\n  }\n")])
        letters = list((ROOT / "sdcard_gtts_dev_v5/audio/letters").glob("*.wav"))
        self.assertEqual(len(letters), 29)
        for path in letters:
            with wave.open(str(path), "rb") as wav:
                pcm = wav.readframes(wav.getnframes()).lstrip(b"\0")
            self.assertIn(b"\0" * 19000, pcm.rstrip(b"\0"), path.name)

    def test_wifi_tool_keeps_the_password_hidden(self):
        tool = (ROOT / "tools/provision_wifi.ps1").read_text(encoding="utf-8")
        self.assertIn("-AsSecureString", tool)
        for sink in ("Out-File", "Set-Content", "Add-Content", "Start-Transcript"):
            self.assertNotIn(sink, tool)
        # Everything shown is a constant string, so no variable can leak.
        shown = re.findall(r"(?:Write-Host|throw)\s+(\S)", tool)
        self.assertGreater(len(shown), 4)
        self.assertEqual(set(shown), {"'"})

    def test_wake_press_never_becomes_a_command(self):
        wake = MASTER[MASTER.index("if (wasIdle && pressed)"):]
        wake = wake[:wake.index("wasIdle=false;")]
        self.assertNotIn("app.handle", wake)
        self.assertIn("app.noteLocalActivity(now)", wake)
        self.assertIn("input.suppressUntilRelease()", wake)

    def test_clock_uses_several_servers_and_stays_verified(self):
        source = (ROOT / "firmware/NetworkManager.h").read_text(encoding="utf-8")
        servers = re.search(r"configTime\(0,0,([^)]*)\)", source).group(1)
        self.assertEqual(servers.count(","), 2)
        run = source[source.index("void run()"):]
        self.assertLess(run.index("configTime("), run.index("if (!unlocked_)"))
        self.assertLess(run.index("time(nullptr)<"), run.index("pollUnread();"))
        self.assertNotRegex(source, r"\.setInsecure\(")

    def test_connection_is_reused_but_closed_when_locked(self):
        source = (ROOT / "firmware/NetworkManager.h").read_text(encoding="utf-8")
        locked = source[source.index("if (!unlocked_) {"):]
        self.assertIn("disconnect();", locked[:locked.index("continue;")])
        self.assertIn("setReuse(true)", source)
        interval = int(re.search(r"pollIntervalMs=(\d+)", source).group(1))
        server = (ROOT / "tools/lan_backend.py").read_text(encoding="utf-8")
        keep_alive = int(re.search(r"timeout_keep_alive=(\d+)", server).group(1))
        self.assertGreater(keep_alive * 1000, interval * 2)


if __name__ == "__main__":
    unittest.main()
