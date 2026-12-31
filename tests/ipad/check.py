"""Summarize all available frames, including interrupted gestures. Never infer a pass from missing data."""
import json
import math
import os
import sys
from pathlib import Path

EXPECTED = [(panel, direction, cancel) for panel in ('episodes', 'comment')
            for direction in ('open', 'close') for cancel in (True, False)]
SYMPTOMS = ('capsule width', 'hot comment', 'expand loss', 'title overlap', 'panel flicker')


def read_frames(path, errors):
    groups = {i: [] for i in range(1, 9)}
    if not path.is_file():
        errors.append('No current raw frame trace')
        return groups
    with path.open(encoding='utf-8') as stream:
        for index, line in enumerate(stream, 1):
            try:
                f = json.loads(line)
                group = groups[f['gesture']]
                if f['frame'] != len(group) + 1:
                    raise ValueError('frame sequence')
                for key in ('timestamp', 'fullWidth', 'trayWidth', 'panelWidth', 'panelHeight'):
                    if not math.isfinite(f[key]) or f[key] < 0:
                        raise ValueError(key)
                for key in ('progress', 'trayAlpha', 'hotAlpha', 'expandAlpha',
                            'titleAlpha', 'overlapAlpha', 'panelAlpha', 'childAlpha'):
                    if not 0 <= f[key] <= 1:
                        raise ValueError(key)
                for key in ('trayPresent', 'panelExpected', 'panelLost'):
                    if type(f[key]) is not bool:
                        raise ValueError(key)
                if f['fullWidth'] <= 0 or (group and f['timestamp'] <= group[-1]['timestamp']):
                    raise ValueError('reference width or timestamp order')
                group.append(f)
            except (KeyError, TypeError, ValueError):
                errors.append(f'Invalid or interrupted raw frame at line {index}')
                break
    return groups


def check(mode, report, groups, errors):
    failures = []
    samples = report.get('samples', [])
    runtime = report.get('runtime', 'unknown')
    width, height = report.get('width', 0), report.get('height', 0)
    if runtime not in ('27.0', '27.0.0') or not width > height >= 600 or not report.get('ready'):
        errors.append('Wrong runtime or landscape not ready')
    if len(samples) != 8 or not report.get('finished'):
        errors.append(f'Gestures incomplete ({len(samples)}/8 started)')
    if report.get('finished') and not (report.get('unrelated') and report.get('disabled')):
        failures.append('Unrelated secondary or disabled plugin changed native sizing')
    lines = [f'### {mode} — iOS {runtime}, {width} × {height}', '',
             '|#|Panel|Direction|Expected|Frames|Drift pt|Model pt|Hot lost|Expand lost|Overlap|Panel lost / eligible|Tray lost|Controls|',
             '|---|---|---|---|---|---|---|---|---|---|---|---|---|']
    observed = {panel: {name: [] for name in SYMPTOMS} for panel in ('episodes', 'comment')}
    for number, event in enumerate(EXPECTED, 1):
        panel, direction, cancel = event
        label = f'{number} {panel} {direction} {"cancel" if cancel else "finish"}'
        row = samples[number-1] if number <= len(samples) else {}
        frames = groups[number]
        prefix = f'|{number}|{panel}|{direction}|{"cancel" if cancel else "finish"}|'
        if not row.get('complete') or row.get('systemCancelled') or (
                row.get('panel'), row.get('direction'), row.get('cancel')) != event:
            errors.append(f'{label}: interrupted or unexpected gesture')
        if not frames:
            lines.append(prefix + '0|—|—|—|—|—|—|—|—|')
            errors.append(f'{label}: no presentation frames')
            continue
        drift = max((abs(f['trayWidth']-f['fullWidth']) for f in frames if f['trayPresent']), default=-1)
        model = row.get('modelDrift', -1)
        hot = sum(f['hotAlpha'] < 0.95 for f in frames)
        expand = sum(f['expandAlpha'] < 0.95 for f in frames)
        overlap = max(f['overlapAlpha'] for f in frames)
        eligible = sum(f['panelExpected'] for f in frames)
        lost = sum(f['panelLost'] for f in frames)
        tray_lost = sum(not f['trayPresent'] or f['trayAlpha'] < 0.95 for f in frames)
        controls = row.get('controls')
        lines.append(prefix + f'{len(frames)}|{drift:.3f}|{model:.3f}|{hot}|{expand}|'
                     f'{overlap:.4f}|{lost}/{eligible}|{tray_lost}|{controls}|')
        if len(frames) < 3 or row.get('changes', 0) < 10 or eligible < 3:
            errors.append(f'{label}: insufficient frame, resize or panel coverage')
        if (row.get('frames') != len(frames) or row.get('panelFrames') != eligible
                or not math.isclose(row.get('widthDrift', -1), drift, abs_tol=1e-5)
                or not math.isclose(row.get('overlapAlpha', -1), overlap, abs_tol=1e-5)):
            errors.append(f'{label}: raw frames differ from host report')
        if drift < 0 or not math.isfinite(model) or model < 0:
            errors.append(f'{label}: invalid width measurement')
        if controls is not True or tray_lost:
            failures.append(f'{label}: original resize, tray visibility or normal interaction failed')
        symptoms = (drift > 0.5, hot > 0, expand > 0, overlap > 0.05, lost > 0)
        for name, found in zip(SYMPTOMS, symptoms):
            if found:
                observed[panel][name].append(number)
                if mode == 'candidate' or panel == 'comment':
                    failures.append(f'{label}: {name}')
        if mode == 'baseline' and panel == 'episodes':
            if not cancel and (drift <= 0.5 or model <= 0.5 or overlap <= 0.05):
                failures.append(f'{label}: required width and title overlap not both reproduced')
        elif model > 0.5:
            failures.append(f'{label}: model width drift')

    lines.extend(['', f'Measurement: **{"INCOMPLETE" if errors else "COMPLETE"}**',
                  '', '|Symptom|Episodes|Comments|', '|---|---|---|'])
    for name in SYMPTOMS:
        results = []
        for panel in ('episodes', 'comment'):
            hits = observed[panel][name]
            if hits:
                result = 'OBSERVED #' + ', '.join(map(str, hits))
            elif errors:
                result = 'UNCONFIRMED'
            elif mode == 'baseline' and panel == 'episodes':
                result = 'NOT REPRODUCED'
                if name in ('expand loss', 'panel flicker'):
                    failures.append(f'Episodes: {name} not reproduced')
            else:
                result = 'CLEAN'
            results.append(result)
        lines.append(f'|{name}|{results[0]}|{results[1]}|')
    problems = errors + failures
    lines.extend('- ' + problem for problem in problems)
    lines.extend(['', f'Phase verdict: **{"FAILED" if problems else "PASSED"}**'])
    return '\n'.join(lines), bool(problems)


if __name__ == '__main__':
    mode, path = sys.argv[1], Path(sys.argv[2])
    if mode not in ('baseline', 'candidate'):
        raise SystemExit('Invalid phase')
    errors = []
    try:
        data = json.loads(path.read_text(encoding='utf-8'))
        if not isinstance(data, dict):
            raise ValueError('Invalid report')
    except (OSError, ValueError):
        data = {}
        errors.append('Current host report missing, unreadable or incomplete')
    groups = read_frames(path.with_name('frames.jsonl'), errors)
    text, failed = check(mode, data, groups, errors)
    print(text, flush=True)
    path.with_name('measurements.md').write_text(text, encoding='utf-8')
    if 'GITHUB_STEP_SUMMARY' in os.environ:
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a', encoding='utf-8') as out:
            print(text, file=out)
    sys.exit(1 if failed else 0)
