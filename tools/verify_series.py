"""Check the archived series independently of the simulator and working build."""
import gzip
import hashlib
import json
from pathlib import Path


def digest(path):
    with gzip.open(path, 'rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def validate(lab, scenario, elf):
    folder = Path('docs/metrics') / lab / scenario
    trace = Path('docs/captures') / lab / (scenario + '.vcd.gz')
    result = json.loads((folder / (scenario + '.result.json')).read_text())
    assert result['valid'] and result['elf'] == elf
    assert result['start'].split('T')[0] == result['end'].split('T')[0] == '2026-12-12'
    assert digest(trace) == result['vcd']
    if 'image' in result:
        assert digest(folder / 'rain.img.gz') == result['image']
    metrics = json.loads((folder / 'metrics.json').read_text())
    assert metrics['firmware'] == elf
    assert not metrics['badrows'] and not metrics.get('wrong')
    assert metrics['led'] == metrics['inputs'] == metrics.get('T', [0])[0]
    if lab == 'lab4':
        stats = json.loads((folder / 'kernel.json').read_text())
        assert stats == metrics['rtos'] and len(stats['tasks']) == 6
        assert stats['heap_min'] > 0 and all(row[1] > 0 for row in stats['tasks'])
    if scenario == 'S2':
        assert all(result['checks'].values()) and result['elapsed'] >= 3600000
        assert metrics['C'][0] == metrics['W'][0] == 121
        assert metrics['T'][0] == 363
    if scenario in ('S3', 'tick100'):
        assert [metrics[k][0] for k in ('Q', 'E', 'R', 'T')] == [451, 41, 1312, 35]
        assert metrics['rx'] == 502 and metrics['H'][-1][6:9] == [0, 0, 0]
    if scenario == 'restart':
        assert metrics['BOOT'][1][-3:] == [33, 33, 0]
        assert metrics['R'][2][:4] == [33, 8, 3200, 30600]
    if scenario == 'torn':
        assert metrics['BOOT'][1][-3:] == [32, 32, 1]
        assert metrics['R'][2][0] == 32
    if scenario == 'absent':
        assert metrics['W'][2][2] == 0 and metrics['X'][2][-1] == 1
    print(lab, scenario, result['elapsed'], 'ms', metrics['led'], 'events')


if __name__ == '__main__':
    identities = {
        'lab3': '601bd1575e53f0971b44c7871e44c4875edfc0eb286c4519ae1b09672a690415',
        'lab4': 'c4223288dbaa4847d2ba2b822906102820e386018e003303893d0afad03b1c01',
    }
    for version, nominal in identities.items():
        for name in ('S1', 'S2', 'S3', 'fault', 'restart', 'absent',
                     'torn', 'stream', 'ramp', 'rehearsal'):
            validate(version, name, nominal)
    validate('lab4', 'tick100', '9ef35c48b7fce80c4baf3fb09020fcdba33c930a73017bf3825651af7cc62e32')
    root = Path('docs/metrics/lab4')
    for name in ('trace', 'diag1', 'diag2', 'diag3', 'diag4'):
        manifest = dict(line.split()[::-1] for line in (root / name / 'sha256').read_text().splitlines())
        assert digest(Path('docs/captures/lab4') / (name + '.vcd.gz')) == manifest['wokwi.vcd']
    inv = (root / 'diag1/trace.uart').read_text().splitlines()
    waits = [list(map(int, line.split()[1:])) for line in inv if line.startswith('INV ')]
    assert len(waits) == 60
    for mode, priority in enumerate((1, 4)):
        rows = [row for row in waits if row[1] == mode]
        assert len(rows) == 30 and all(row[4] == priority for row in rows)
        values = [row[3] for row in rows]
        print('mode', mode, 'min/mean/max us', min(values), sum(values)/len(rows), max(values))
    assert 'QUEUE 4 28 0 4321' in inv and 'STARVE 200011 0 200104 0 0' in inv
    for number, outcome in enumerate(('FATAL 8001', 'RESUMED 111 0', 'FATAL 8002'), 2):
        assert outcome in (root / f'diag{number}/trace.uart').read_text().splitlines()
