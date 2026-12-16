"""Generate web installer assets only from successful builds. Never programs hardware."""
import json, pathlib, shutil, re, sys, hashlib
root=pathlib.Path(__file__).resolve().parents[1]
out=root/'pages-output'
if out.exists(): shutil.rmtree(out)
out.mkdir()
catalog={}
targets=[('Pump','PumpController','PumpController',''),('Gateway','Gateway_WT32','Gateway','ESP32'),('PanelWT32','RemotePanel_WT32','RemotePanel','ESP32'),('PanelP4','RemotePanel_P4','RemotePanel','ESP32-P4'),('PanelP4V3','RemotePanel_P4_V3','RemotePanel','ESP32-P4')]
version_match=re.search(r'TEXT\[\]="([0-9.]+)"', (root/'Shared/VersionInfo.h').read_text())
if not version_match: raise RuntimeError('Firmware version missing')
version=version_match.group(1)
for key,label,sketch,chip in targets:
    src=root/'Build'/label; dest=out/key; dest.mkdir()
    pup=root/'Build'/(label+'.pup'); shutil.copy2(pup,dest/pup.name)
    downloads={'PUP':f'firmware/{key}/{pup.name}'}
    ext='bin' if chip else 'hex'; app=src/f'{sketch}.ino.{ext}'
    shutil.copy2(app,dest/app.name); downloads[ext.upper()]=f'firmware/{key}/{app.name}'
    e={'version':version,'downloads':downloads}
    if chip:
        # Arduino export commonly produces a merged image with origin zero.
        # Require it; do not guess individual bootloader/partition offsets.
        merged=src/f'{sketch}.ino.merged.bin'
        if not merged.is_file() or merged.stat().st_size<app.stat().st_size:
            raise RuntimeError(f'{key}: missing merged flash image; inspect core output')
        shutil.copy2(merged,dest/merged.name)
        downloads['Vollimage']=f'firmware/{key}/{merged.name}'
        manifest={'name':'MMS '+label,'version':version,'new_install_prompt_erase':True,'builds':[{'chipFamily':chip,'parts':[{'path':merged.name,'offset':0}]}]}
        (dest/'manifest.json').write_text(json.dumps(manifest,indent=2))
        e['manifest']=f'firmware/{key}/manifest.json'
    e['sha256']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in dest.iterdir() if p.is_file()}
    catalog[key]=e
(out/'catalog.json').write_text(json.dumps(catalog,indent=2))
