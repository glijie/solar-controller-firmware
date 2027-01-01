#!/usr/bin/env python3
"""Run the supplied Core regression scripts against unmodified official reference sources in a temporary copy."""
import argparse, os, shutil, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("core",type=Path,help="Directory of unpacked Core .04 (2027) Arduino project")
args=p.parse_args(); core=args.core.resolve()
if not (core/"tests"/"run_host_tests.sh").is_file(): p.error("Core test scripts missing")
if shutil.which("bash") is None: p.error("Run this regression suite in Linux/WSL with bash and g++")
with tempfile.TemporaryDirectory(prefix="sc-reference-tests-") as tmp:
    copy=Path(tmp)/"core";shutil.copytree(core,copy)
    plugins=copy/"src"/"plugins"
    # Test a truly bare reference copy, never alter the user's installation.
    shutil.rmtree(plugins);plugins.mkdir()
    for name in ("run_host_tests.sh","run_syntax_smoke.sh","run_deferred_ready_tests.sh","run_compact_nvs_tests.sh"):
        subprocess.run(["bash",str(copy/"tests"/name)],cwd=copy,check=True)
    for folder in (ROOT/"examples"/"reference_plugins").iterdir():
        if folder.is_dir(): shutil.copytree(folder,plugins/folder.name)
    for name in ("run_kemo_tests.sh","run_robotdyn_tests.sh","run_gp8630n_tests.sh","run_mixed_plugins_tests.sh"):
        subprocess.run(["bash",str(copy/"tests"/name)],cwd=copy,check=True)
print("All reference regression scripts passed. No Core source changed.")
