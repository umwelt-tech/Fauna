"""Offline audit of embedded photographic credits, content and profile order."""
from pathlib import Path
import hashlib
import json
import re

root = Path(__file__).resolve().parent.parent
bank = (root/'sound/Wildlife.bin').read_bytes()
index = (root/'sound/Wildlife.inc').read_text().splitlines()
manifest = json.loads((root/'tools/wildlife.json').read_bytes())
voices = re.findall(r'^    \{"(.*?)", "', (root/'sound/Calls.inc').read_text(), re.M)
assert len(index)==len(manifest)==40 and voices==[r['voice'] for r in manifest]+['Human']
offset=0
for entry, line in zip(manifest, index):
    a, n, photo, obs = map(int,line.lstrip('{').split(',')[:4])
    assert a==offset and photo==entry['photo'] and obs==entry['observation']
    assert entry['artist'] in line and entry['taxon'] in line
    assert hashlib.sha256(bank[a:a+n]).hexdigest()==entry['sha256']
    offset+=n
assert len(bank)==offset
print('All 40 photos verified, including credits, voice mapping and stored hashes')
