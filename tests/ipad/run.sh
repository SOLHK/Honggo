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
case "$2" in
    build)
        printf '%s %s iPad Pro 11-inch M5 iOS 27.0\n' "$mode" "$4" | tee "$evidence/source.txt"
        python3 tests/ipad/project.py "$3" "$work"
        xcodebuild build-for-testing "${args[@]}" -resultBundlePath "$evidence/build.xcresult"
        ;;
    test)
        touch "$work/test-start"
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
        if container=$(xcrun simctl get_app_container "$IPAD_ID" "$bundle" data); then
            for file in split.json frames.jsonl; do
                source="$container/Documents/$file"
                if [[ -f "$work/test-start" && -f "$source" && "$source" -nt "$work/test-start" ]]; then
                    cp "$source" "$evidence/$file"
                else
                    echo "No current $file" >> "$evidence/collection.txt"
                fi
            done
        else
            echo 'Simulator app container unavailable.' > "$evidence/collection.txt"
        fi
        python3 tests/ipad/check.py "$mode" "$evidence/split.json"
        ;;
    *) exit 2 ;;
esac
