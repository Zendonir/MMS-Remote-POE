#!/usr/bin/env python3
"""USB recovery for the NEW bootloader only. Requires pyserial. No standard Arduino upload."""
import sys, time, struct, zlib
from pack import app,LIMIT

def crc16(d):
    c=65535
    for x in d:
        c^=x
        for _ in range(8):c=(c>>1)^0xa001 if c&1 else c>>1
    return c

def frame(cmd,addr,data=b''):
    if len(data)>16:raise ValueError('data')
    b=bytes([0xb7,cmd])+struct.pack('<H',addr)+data.ljust(16,b'\0')+b'\0\0'
    return b+struct.pack('<H',crc16(b))

def main():
    if len(sys.argv)!=3:raise SystemExit('python uart_recovery.py COMxx PumpController.ino.hex')
    import serial
    data=app(sys.argv[2]); crc=zlib.crc32(data)
    if input('Maschine stillgesetzt, Motor/Ventile getrennt, neuer Bootloader installiert? JA eingeben: ')!='JA':return
    with serial.Serial(sys.argv[1],115200,timeout=1,write_timeout=2) as s:
        s.dtr=False;time.sleep(.1);s.dtr=True;time.sleep(.15);s.reset_input_buffer()
        def cmd(c,a=0,d=b'',expect=None):
            s.write(frame(c,a,d)); r=s.read(8)
            if len(r)!=8 or r[:3]!=bytes([0xb7,c,0]) or crc16(r[:6])!=int.from_bytes(r[6:],'little') or (expect is not None and int.from_bytes(r[4:6],'little')!=expect) or (c==4 and r[3]!=1):raise RuntimeError('No valid ACK: '+r.hex()+'; restart/recovery required')
        cmd(1);cmd(2,LIMIT,struct.pack('<I',crc),0)
        for a in range(0,LIMIT,16):
            cmd(3,a,data[a:a+16],a+16)
            if not a%2048: print(f'{a}/{LIMIT}')
        cmd(4,LIMIT,expect=LIMIT);print('Full flash CRC confirmed. Verify application operation separately.')
if __name__=='__main__':main()
