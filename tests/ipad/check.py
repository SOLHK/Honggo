"""Accept only measured, complete baseline/candidate reports from the fixture."""
import json
import math
import os
import sys
from pathlib import Path


def check(mode, report):
    if mode not in ('baseline', 'candidate'):
        raise ValueError('invalid phase')
    if report['runtime'] not in ('27.0', '27.0.0') or not report['width'] > report['height'] >= 600:
        raise ValueError('wrong runtime or orientation')
    if not report['unrelated'] or not report['disabled']:
        raise ValueError('native width changed outside target')
    expected = [(panel, direction, cancel) for panel in ('episodes', 'comment')
                for direction in ('open', 'close') for cancel in (True, False)]
    samples = report['samples']
    if len(samples) != len(expected):
        raise ValueError('missing gestures')
    for sample, event in zip(samples, expected):
        if (sample['panel'], sample['direction'], sample['cancel']) != event:
            raise ValueError('incorrect gesture sequence')
        if sample['frames'] < 3 or sample['changes'] < 10 or not sample['controls']:
            raise ValueError(f'incomplete samples or native control failure: {event}')
        width, alpha = sample['widthDrift'], sample['overlapAlpha']
        if not math.isfinite(width) or width < 0 or not 0 <= alpha <= 1:
            raise ValueError('invalid metrics')
        if mode == 'baseline' and event[0] == 'episodes':
            if not event[2] and (width <= 0.5 or alpha <= 0.05):
                raise ValueError(f'both symptoms not observed: {event}')
        elif width > 0.5 or alpha > 0.05:
            raise ValueError(f'unstable width or title overlap: {event}')


if __name__ == '__main__':
    data = json.loads(Path(sys.argv[2]).read_text())
    print(json.dumps(data, sort_keys=True, allow_nan=False), flush=True)
    if 'GITHUB_STEP_SUMMARY' in os.environ:
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a') as out:
            print('###', sys.argv[1], data['runtime'], data['width'], '×', data['height'], file=out)
            print('|Panel|Direction|Cancelled|Frames|Max drift (pt)|Peak overlap|Controls|',file=out)
            print('|---|---|---|---|---|---|---|',file=out)
            for row in data['samples']:
                print('|{panel}|{direction}|{cancel}|{frames}|{widthDrift:.2f}|{overlapAlpha:.3f}|{controls}|'.format(**row),file=out)
    check(sys.argv[1], data)
