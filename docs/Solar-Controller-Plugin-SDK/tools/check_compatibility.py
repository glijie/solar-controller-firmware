#!/usr/bin/env python3
"""Compare exact SDK and external contract of Core .04 (2027). A difference requires review, not automatic modification."""
import argparse, hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("core",type=Path,help="Unpacked Arduino Core project")
a=p.parse_args(); core=a.core.resolve()
ok=True;count=0
for ref in sorted((ROOT/"host_sdk").iterdir()):
    if not ref.is_file(): continue
    f=core/"src"/"plugin_api"/ref.name;count+=1
    equal=f.is_file() and f.read_bytes()==ref.read_bytes()
    print(("OK   " if equal else "REVIEW ")+str(f.relative_to(core)));ok &= equal
for line in (ROOT/"docs"/"EXTERNAL_CONTRACT_V2027_01_01_04.sha256").read_text().splitlines():
    if not line.strip():continue
    digest,rel=line.split(None,1);f=core/rel.strip();count+=1
    equal=f.is_file() and hashlib.sha256(f.read_bytes()).hexdigest()==digest
    print(("OK   " if equal else "REVIEW ")+rel.strip());ok &= equal
if not ok: print("Source differs from tested .04 (2027) contract: review and rerun tests. No files changed.");raise SystemExit(1)
print(f"PASS: {count} SDK/external contract files identical to tested .04 (2027) baseline. No files changed.")
