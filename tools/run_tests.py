#!/usr/bin/env python3
"""Portable host checks; requires g++ (or --cxx) and Python 3."""
import argparse,pathlib,subprocess,sys,tempfile
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--cxx',default='g++');a=p.parse_args()
subprocess.run([sys.executable,str(root/'tools/sync_shared.py'),'--check'],check=True)
with tempfile.TemporaryDirectory() as d:
    for test in sorted((root/'tests').glob('test_*.cpp')):
        print(test.name,flush=True);exe=pathlib.Path(d)/(test.stem+'.exe')
        subprocess.run([a.cxx,'-std=c++17','-I'+str(root/'tests/net_mock'),'-DCONFIG_IDF_TARGET_ESP32=1',str(test),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
subprocess.run([sys.executable,str(root/'tests/test_update.py')],check=True)
