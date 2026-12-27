# Honggo engineering handoff

Read `docs/AD_AUDIT_7.4.3.33.md` before repeating host reverse engineering. The audit
directory records host hashes, Objective-C methods/ABI/file offsets, disassembly,
REA output and the boundary between verified branches and remaining candidates.
Reuse these results when the host executable SHA-256 matches; inspect only new
entry points or changed code. A different host build requires a new identity check.

推送 `test` 默认先升版本号，并同步更新 `src/ReleaseNotes.h`。用
`python tools/version.py --next` 查看下一版本。修订号和次版本号只用 0–9，
到 9 后再升一级就归零并向左进位，例如 `2.0.9 → 2.1.0`、`2.9.9 → 3.0.0`。
禁止把这两段累加到 10、11 或更大。用户明确指定版本时按指定版本执行。

Use only `MAJOR.MINOR.PATCH` for both `test` and `main`. Never append a suffix
to new Honggo versions, settings, diagnostics or filenames. Tag test builds
`test-vMAJOR.MINOR.PATCH` and stable releases `vMAJOR.MINOR.PATCH`.
Publish test prereleases after required CI checks. Keep each source commit
and artifact SHA-256 together and distinguish CI from device acceptance.

Keep fixes focused and validate host method ABI at the hook boundary. Do not
disable generic UIKit/Lynx views, forge reward callbacks, or suppress a callback
without checking the host's declined path. Preserve manual business actions and
ordinary drama playback. Add a targeted regression for changed control flow;
run compilation and critical checks without redundant unchanged full rebuilds.

Report evidence, remaining uncertainty and failed checks honestly. Raw IPA,
screenshots and user diagnostic logs stay outside the repository. Commit only
sanitized statistics, relevant symbol metadata and analysis evidence.
