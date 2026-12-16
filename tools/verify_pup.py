#!/usr/bin/env python3
"""Offline verification of PUP7 files or ZIP (does not program hardware)."""
import argparse, hashlib, json, pathlib, struct, zipfile, zlib

def verify(data,name):
    if len(data)<16: raise ValueError(f'{name}: truncated header')
    magic,role,reserved,n,crc=struct.unpack('<4sB3sII',data[:16]);payload=data[16:]
    if magic!=b'PUP7' or reserved!=b'\0'*3 or role not in (1,2,3):raise ValueError(f'{name}: invalid PUP7 header')
    if len(payload)!=n:raise ValueError(f'{name}: length {len(payload)} != {n}')
    actual=zlib.crc32(payload)
    if actual!=crc:raise ValueError(f'{name}: CRC {actual:08X} != {crc:08X}')
    if role==3:
        if n!=0x7000 or payload[:2]==b'\xff\xff':raise ValueError(f'{name}: invalid AVR image')
        chip='ATmega328P application'
    else:
        if not 256<n<=0x300000 or payload[0]!=0xe9:raise ValueError(f'{name}: invalid ESP image')
        chipid=struct.unpack_from('<H',payload,12)[0];chip={0:'ESP32',18:'ESP32-P4'}.get(chipid,f'unknown ({chipid})')
        if chipid not in (0,18):raise ValueError(f'{name}: unsupported ESP chip {chipid}')
        if role==2 and chipid!=0:raise ValueError(f'{name}: wrong Gateway MCU')
    return {'file':name,'role':{1:'panel',2:'gateway',3:'pump'}[role],'chip':chip,'payload_bytes':n,'crc32':f'{crc:08X}','sha256':hashlib.sha256(data).hexdigest()}

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('paths',nargs='+',type=pathlib.Path);args=ap.parse_args();rows=[]
    for p in args.paths:
        if p.suffix.lower()=='.zip':
            with zipfile.ZipFile(p) as z:
                for name in z.namelist():
                    if name.lower().endswith('.pup'):rows.append(verify(z.read(name),name.replace('\\','/')))
        else: rows.append(verify(p.read_bytes(),p.name))
    if not rows: raise SystemExit('No PUP files found')
    print(json.dumps(rows,indent=2))
if __name__=='__main__':main()
