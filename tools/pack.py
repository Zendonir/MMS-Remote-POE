#!/usr/bin/env python3
"""Build/inspect PUP7 bundles and ISP provisioning images; never writes hardware."""
import argparse, pathlib, struct, zlib, hashlib
LIMIT=0x7000

def readhex(path):
    out={}; base=0; eof=False
    for n,line in enumerate(pathlib.Path(path).read_text().splitlines(),1):
        if not line.strip(): continue
        if eof or not line.startswith(':'): raise ValueError(f'{path}:{n}: invalid record')
        r=bytes.fromhex(line[1:]); length=r[0]; addr=int.from_bytes(r[1:3],'big'); t=r[3]; d=r[4:-1]
        if len(r)!=length+5 or sum(r)&255: raise ValueError(f'{path}:{n}: checksum/length')
        if t==0:
            for i,v in enumerate(d):
                a=base+addr+i
                if a in out: raise ValueError('overlapping HEX records')
                out[a]=v
        elif t==1:
            if length or addr: raise ValueError('invalid EOF')
            eof=True
        elif t in (2,4):
            if length!=2 or addr: raise ValueError('invalid extended address')
            base=int.from_bytes(d,'big')<<(4 if t==2 else 16)
        elif t in (3,5):
            if length!=4: raise ValueError('invalid start record')
        else: raise ValueError('unknown record type')
    if not eof: raise ValueError('missing EOF')
    return out

def writehex(path, data):
    def rec(addr,t,d):
        r=bytes([len(d)])+addr.to_bytes(2,'big')+bytes([t])+d
        return ':'+(r+bytes([-sum(r)&255])).hex().upper()
    lines=[]
    for a in range(0,len(data),16): lines.append(rec(a,0,data[a:a+16]))
    pathlib.Path(path).write_text('\n'.join(lines+[rec(0,1,b'')])+'\n')

def area(d,lo,hi):
    if not d or min(d)<lo or max(d)>=hi: raise ValueError(f'HEX outside expected {lo:04x}..{hi-1:04x}')
    return bytes(d.get(i,255) for i in range(lo,hi))

def app(path):
    data=area(readhex(path),0,LIMIT)
    if data[:2]==b'\xff\xff': raise ValueError('reset vector missing')
    return data

def package(role,data):
    if role==3:
        if len(data)!=LIMIT: raise ValueError('invalid AVR size')
    elif not (256<len(data)<=0x300000 and data[0]==0xe9): raise ValueError('not an ESP application binary')
    return b'PUP7'+bytes([role,0,0,0])+struct.pack('<II',len(data),zlib.crc32(data))+data

def main():
    p=argparse.ArgumentParser(description=__doc__); sp=p.add_subparsers(dest='cmd',required=True)
    q=sp.add_parser('bundle');q.add_argument('role',choices=['panel','gateway','pump']);q.add_argument('input');q.add_argument('output')
    q=sp.add_parser('isp');q.add_argument('app');q.add_argument('boot');q.add_argument('eeprom_backup');q.add_argument('outdir')
    q=sp.add_parser('inspect');q.add_argument('input')
    a=p.parse_args()
    if a.cmd=='bundle':
        role={'panel':1,'gateway':2,'pump':3}[a.role]; data=app(a.input) if role==3 else pathlib.Path(a.input).read_bytes(); pathlib.Path(a.output).write_bytes(package(role,data));print(f'{a.role}: {len(data)} bytes, CRC32 {zlib.crc32(data):08X}')
    elif a.cmd=='isp':
        av=app(a.app); boot=area(readhex(a.boot),LIMIT,0x8000)
        if boot[:2]==b'\xff\xff': raise ValueError('boot reset vector missing')
        e=bytearray(area(readhex(a.eeprom_backup),0,1024))
        if e[-2:]!=b'\xff\xff': raise ValueError('EEPROM marker addresses already used; review first')
        e[-2:]=b'\xa5\x5a'; dst=pathlib.Path(a.outdir);dst.mkdir(exist_ok=True,parents=True)
        writehex(dst/'PumpBoard_Initial_Flash.hex',av+boot);writehex(dst/'PumpBoard_Initial_EEPROM.hex',e)
        print('ISP provisioning files generated; do not flash before review and bench approval.')
    else:
        d=readhex(a.input); print(f'{len(d)} bytes, range {min(d):04X}..{max(d):04X}, sha256={hashlib.sha256(bytes(d[i] for i in sorted(d))).hexdigest()}')
if __name__=='__main__':main()
