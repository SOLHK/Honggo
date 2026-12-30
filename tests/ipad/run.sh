#!/usr/bin/env bash
set -euo pipefail
mode=$1
work="$RUNNER_TEMP/split-$mode"
bundle=org.honggo.regression.Split
destination="platform=iOS Simulator,id=$IPAD_ID"
args=(-quiet -project "$work/Split.xcodeproj" -scheme Split
      -destination "$destination" -derivedDataPath "$work/Derived")
case "$2" in
    build)
        printf '%s %s iPad Pro 11-inch M5 iOS 27.0\n' "$mode" "$4"
        python3 tests/ipad/project.py "$3" "$work"
        xcodebuild build-for-testing "${args[@]}"
        ;;
    test)
        # Xcode handles boot and teardown. Do not block on a separate bootstatus wait.
        xcodebuild test-without-building "${args[@]}" -parallel-testing-enabled NO \
            -maximum-concurrent-test-simulator-destinations 1 -collect-test-diagnostics never \
            -only-testing:SplitUI/HGEdgeTests/testSplitGestures
        ;;
    check)
        container=$(xcrun simctl get_app_container "$IPAD_ID" "$bundle" data)
        python3 tests/ipad/check.py "$mode" "$container/Documents/split.json"
        ;;
    *) exit 2 ;;
esac
