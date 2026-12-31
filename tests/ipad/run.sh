#!/usr/bin/env bash
set -euo pipefail
mode=$1
case "$mode" in baseline|candidate) ;; *) exit 2 ;; esac
work="$RUNNER_TEMP/split-$mode"
evidence="$work/evidence"
mkdir -p "$evidence"
bundle=org.honggo.regression.Split
destination="platform=iOS Simulator,id=$IPAD_ID"
args=(-project "$work/Split.xcodeproj" -scheme Split
      -destination "$destination" -derivedDataPath "$work/Derived")
# Xcode can shut down the device before the check step. Keep the most
# recent files from this run, even if the test is interrupted.
collect() {
    local container source file
    container=$(xcrun simctl get_app_container "$IPAD_ID" "$bundle" data 2>/dev/null) || return 0
    for file in split.json frames.jsonl edge-touch.txt; do
        source="$container/Documents/$file"
        if [[ -f "$work/test-start" && -f "$source" && "$source" -nt "$work/test-start" ]]; then
            cp "$source" "$evidence/$file.tmp" && mv "$evidence/$file.tmp" "$evidence/$file" || true
        fi
    done
}
case "$2" in
    build)
        printf '%s %s iPad Pro 11-inch M5 iOS 27.0\n' "$mode" "$4" | tee "$evidence/source.txt"
        python3 tests/ipad/project.py "$3" "$work"
        xcodebuild build-for-testing "${args[@]}" -resultBundlePath "$evidence/build.xcresult"
        ;;
    test)
        touch "$work/test-start"
        (while [[ ! -f "$work/test-end" ]]; do collect; sleep 1; done) &
        collector=$!
        trap 'touch "$work/test-end"; wait "$collector" || true' EXIT
        xcodebuild test-without-building "${args[@]}" -parallel-testing-enabled NO \
            -maximum-concurrent-test-simulator-destinations 1 -resultBundlePath "$evidence/test.xcresult" \
            -only-testing:SplitUI/HGEdgeTests/testSplitGestures 2>&1 | tee "$evidence/xctest.txt"
        ;;
    assertions)
        summary="$evidence/assertions.txt"
        printf 'Build: %s\nXCTest: %s\n' "$BUILD_OUTCOME" "$TEST_OUTCOME" > "$summary"
        if [[ -d "$evidence/test.xcresult" ]] &&
           xcrun xcresulttool get test-results summary \
               --path "$evidence/test.xcresult" > "$evidence/test-summary.json"; then
            python3 - "$evidence/test-summary.json" >> "$summary" <<'PY'
import json, sys
from pathlib import Path
data = json.loads(Path(sys.argv[1]).read_text())
print("Result:", data.get("result"), "Tests:", data.get("totalTestCount"))
for failure in data.get("testFailures", []):
    print(failure.get("testIdentifierString"), failure.get("failureText", failure.get("message")))
PY
        else
            echo 'XCTest result unavailable or incomplete.' >> "$summary"
        fi
        grep -E 'error:|[Tt]imeout|Gesture [1-8]/8' "$evidence/xctest.txt" >> "$summary" || true
        cat "$summary"
        cat "$summary" >> "$GITHUB_STEP_SUMMARY"
        ;;
    check)
        collect
        if [[ -f "$evidence/edge-touch.txt" ]]; then
            head -n 12 "$evidence/edge-touch.txt"
            tail -n 8 "$evidence/edge-touch.txt"
        fi
        python3 tests/ipad/check.py "$mode" "$evidence/split.json"
        ;;
    *) exit 2 ;;
esac
