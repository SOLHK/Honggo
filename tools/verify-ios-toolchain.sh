#!/usr/bin/env bash
set -euo pipefail
source_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
work="$source_root/build/toolchain"
mkdir -p "$work"
# Require Xcode 26+ with iPhoneOS/Simulator 26+ SDKs without pinning a single
# minor SDK release. Honor DEVELOPER_DIR and HG_SIMULATOR_OS when explicitly set.
xcodebuild -version | tee "$work/xcode-version.txt"
xcrun --sdk iphoneos --show-sdk-version > "$work/device-sdk.txt"
xcrun --sdk iphonesimulator --show-sdk-version > "$work/simulator-sdk.txt"
xcrun simctl list --json > "$work/simulators.json"
sim_os=$(python3 - "$work" <<'PY'
import json
import os
import re
import sys
from pathlib import Path

root = Path(sys.argv[1])
xcode_text = (root / "xcode-version.txt").read_text().strip()
device_sdk = (root / "device-sdk.txt").read_text().strip()
simulator_sdk = (root / "simulator-sdk.txt").read_text().strip()
m_xcode = re.search(r"^Xcode\s+(\d+(?:\.\d+)*)$", xcode_text, re.M)

def major(ver: str) -> int:
    m = re.fullmatch(r"(\d+)\.\d+(?:\.\d+)?", ver)
    if not m:
        raise SystemExit(f"Invalid version string: {ver!r}")
    return int(m.group(1))

if not m_xcode or major(m_xcode.group(1)) < 26 or major(device_sdk) < 26 or major(simulator_sdk) < 26:
    raise SystemExit(
        f"Xcode 26+ with iPhoneOS/Simulator 26+ SDKs is required "
        f"(got {xcode_text!r}, device={device_sdk!r}, sim={simulator_sdk!r})"
    )

requested = os.environ.get("HG_SIMULATOR_OS", "").strip()
if requested:
    if major(requested) < 26:
        raise SystemExit(f"HG_SIMULATOR_OS must be iOS 26+ (got {requested!r})")
    print(requested)
    raise SystemExit(0)

inventory = json.loads((root / "simulators.json").read_text())
available = []
for rt in inventory.get("runtimes", []):
    if rt.get("isAvailable") is not True:
        continue
    if not rt.get("identifier", "").startswith("com.apple.CoreSimulator.SimRuntime.iOS-"):
        continue
    ver = rt.get("version", "")
    if not re.fullmatch(r"\d+\.\d+(?:\.\d+)?", ver):
        continue
    parts = tuple(map(int, ver.split(".")))
    if parts[0] >= 26:
        available.append((parts, ver))
if not available:
    raise SystemExit("No available iOS 26+ simulator runtime found")

sim_parts = tuple(map(int, simulator_sdk.split(".")))
exact = [ver for parts, ver in available if parts == sim_parts]
if exact:
    print(exact[0])
else:
    same_minor = [ver for parts, ver in sorted(available) if parts[:2] == sim_parts[:2]]
    print(same_minor[-1] if same_minor else sorted(available)[-1][1])
PY
)
python3 "$source_root/tools/simulator_target.py" "$work/simulators.json" --os "$sim_os" --record "$work/selection.json"
python3 - "$work" "$sim_os" <<'PY'
import json
import os
import re
import sys
from pathlib import Path

root = Path(sys.argv[1])
sim_os = sys.argv[2]
xcode_text = (root / "xcode-version.txt").read_text().strip()
xcode_version = re.search(r"^Xcode\s+(\d+(?:\.\d+)*)$", xcode_text, re.M).group(1)
device_sdk = (root / "device-sdk.txt").read_text().strip()
simulator_sdk = (root / "simulator-sdk.txt").read_text().strip()
evidence = json.loads((root / "selection.json").read_text())
evidence.update(
    xcode=xcode_text,
    xcodeVersion=xcode_version,
    deviceSDK=device_sdk,
    simulatorSDK=simulator_sdk,
    developerDirectory=os.environ.get("DEVELOPER_DIR", ""),
    runnerImage=os.environ.get("ImageOS", ""),
    runnerImageVersion=os.environ.get("ImageVersion", ""),
    workflowRun=os.environ.get("GITHUB_RUN_ID", ""),
)
(root / "BUILD-ENVIRONMENT.json").write_text(json.dumps(evidence, indent=2) + "\n")
github_env = os.environ.get("GITHUB_ENV", "")
if github_env:
    with open(github_env, "a", encoding="utf-8") as fh:
        fh.write(f"HG_SIMULATOR_OS={sim_os}\n")
github_output = os.environ.get("GITHUB_OUTPUT", "")
if github_output:
    with open(github_output, "a", encoding="utf-8") as fh:
        fh.write(f"xcode_version={xcode_version}\n")
        fh.write(f"sdk_version={device_sdk}\n")
        fh.write(f"simulator_os={sim_os}\n")
print(json.dumps(evidence, indent=2))
PY
