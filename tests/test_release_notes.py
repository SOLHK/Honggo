import unittest

from tools.release_notes import release_notes
from tools.version import ROOT, read_version


class ReleaseNotesTests(unittest.TestCase):
    def test_only_requested_version(self):
        source = '@[@"2.0.30", @"旧内容。"], @[@"2.0.3", @"修复标题。优化间距。"]'
        self.assertEqual(release_notes("2.0.3", source), "- 修复标题。\n- 优化间距。")

    def test_reject_missing_duplicate_or_english(self):
        entry = '@[@"2.0.3", @"新内容。"]'
        for source in ("", entry + entry, '@[@"2.0.3", @"testing build"]',
                       '@[@"2.0.3", @"新内容。Source commit"]', '@[@"2.0.3", @"123"]'):
            with self.subTest(source=source), self.assertRaises(ValueError):
                release_notes("2.0.3", source)

    def test_current_version_has_chinese_notes(self):
        source = (ROOT / "src/ReleaseNotes.h").read_text(encoding="utf-8")
        self.assertTrue(release_notes(read_version(), source).startswith("- "))
