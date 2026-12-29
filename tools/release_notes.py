"""从插件内的版本记录生成公开的中文更新日志。"""

import json
import re
from pathlib import Path


def release_notes(version, source):
    pattern = r'@\[\s*@"' + re.escape(version) + r'"\s*,\s*@("(?:[^"\\]|\\.)*")\s*\]'
    entries = re.findall(pattern, source)
    if len(entries) != 1:
        raise ValueError(f"请在 src/ReleaseNotes.h 中为 {version} 提供唯一的更新记录")
    notes = json.loads(entries[0]).strip()
    if not re.search(r'[\u3400-\u9fff]', notes) or re.search('[A-Za-z]', notes):
        raise ValueError(f"{version} 的更新日志只允许中文，请用中文描述本次改动")
    return "\n".join("- " + line.strip() for line in re.split(r"(?<=。)|\n", notes) if line.strip())


if __name__ == "__main__":
    from version import read_version
    header = Path(__file__).resolve().parents[1] / "src/ReleaseNotes.h"
    print(release_notes(read_version(), header.read_text(encoding="utf-8")))
