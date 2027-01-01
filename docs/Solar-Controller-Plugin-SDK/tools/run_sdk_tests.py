#!/usr/bin/env python3
"""Offline host test. Uses snapshot by default or actual Core path. Never edits Core."""
import argparse, os, shutil, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--core",type=Path,help="Path to unpacked Core Arduino project (optional)")
p.add_argument("--cxx",default=os.environ.get("CXX","g++"),help="C++11 compiler")
args=p.parse_args()
source=args.core.resolve()/"src"/"plugin_api" if args.core else ROOT/"host_sdk"
if not source.is_dir(): p.error(f"SDK not found: {source}")
if shutil.which(args.cxx) is None: p.error("C++ compiler not found. Install g++ or specify --cxx.")
names=("PluginApi.h","PluginRegistry.h","PluginRegistry.cpp","PluginManager.h","PluginManager.cpp","PluginSelection.h","PluginSelection.cpp","PluginChoice.h","PluginChoice.cpp")
with tempfile.TemporaryDirectory(prefix="sc-sdk-test-") as tmp:
    root=Path(tmp); api=root/"src"/"plugin_api"; api.mkdir(parents=True)
    for name in names: shutil.copy2(source/name,api/name)
    demo=root/"src"/"plugins"/"sdk_demo"
    shutil.copytree(ROOT/"templates"/"sdk_demo",demo)
    exe=root/("sdk_test.exe" if os.name=="nt" else "sdk_test")
    files=[api/n for n in names if n.endswith(".cpp")]+list(demo.glob("*.cpp"))+[ROOT/"tests"/"test_kit.cpp"]
    subprocess.run([args.cxx,"-std=c++11","-Wall","-Wextra","-Werror","-O2","-I",str(api),*[str(f) for f in files],"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    storage_exe=root/("storage_test.exe" if os.name=="nt" else "storage_test")
    storage_files=[api/n for n in names if n.endswith(".cpp")]+[ROOT/"tests"/"test_compact_selections.cpp"]
    subprocess.run([args.cxx,"-std=c++11","-Wall","-Wextra","-Werror","-O2","-I",str(api),*[str(f) for f in storage_files],"-o",str(storage_exe)],check=True)
    subprocess.run([str(storage_exe)],check=True)
print("Core source unchanged. No Arduino build or device upload performed.")
