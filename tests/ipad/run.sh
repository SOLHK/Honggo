#!/usr/bin/env bash
set -euo pipefail
mode=$1
source_dir=$2
revision=$3
work="$RUNNER_TEMP/split-$mode"
mkdir -p "$work"
python3 tests/ipad/project.py "$source_dir" "$work"
# Use the same exact model and runtime on both runs. Never substitute an iPhone.
runtime=com.apple.CoreSimulator.SimRuntime.iOS-27-0
model=$(xcrun simctl list devicetypes -j | python3 -c '
import json,sys
print(next(d["identifier"] for d in json.load(sys.stdin)["devicetypes"] if d["name"]=="iPad Pro 11-inch (M5)"))')
id=$(xcrun simctl create "Split-$mode" "$model" "$runtime")
trap 'xcrun simctl shutdown "$id" >/dev/null 2>&1 || true; xcrun simctl delete "$id"' EXIT
xcrun simctl boot "$id"
xcrun simctl bootstatus "$id" -b
printf '%s %s %s %s\n' "$mode" "$revision" "$model" "$runtime"
xcodebuild test -quiet -project "$work/Split.xcodeproj" -scheme Split \
    -destination "platform=iOS Simulator,id=$id" -derivedDataPath "$work/Derived" \
    -parallel-testing-enabled NO -maximum-concurrent-test-simulator-destinations 1 \
    -collect-test-diagnostics never -only-testing:SplitUI/HGEdgeTests/testSplitGestures
container=$(xcrun simctl get_app_container "$id" org.honggo.regression.Split data)
python3 tests/ipad/check.py "$mode" "$container/Documents/split.json"
