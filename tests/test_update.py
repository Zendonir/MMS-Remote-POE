import pathlib, sys, tempfile, struct, zlib, unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'))
from pack import readhex, writehex, area, app, package, LIMIT
from uart_recovery import crc16, frame
from verify_pup import verify
class Tests(unittest.TestCase):
 @unittest.skipUnless((pathlib.Path(__file__).resolve().parents[1]/'Recovery'/'PumpBoard_ISP_Backup.hex').is_file(), 'private recovery backups not present')
 def test_backup(self):
  p=pathlib.Path(__file__).resolve().parents[1]/'Recovery'
  d=area(readhex(p/'PumpBoard_ISP_Backup.hex'),0,32768)
  o=area(readhex(p/'Original_Pump.hex'),0,32768)
  e=area(readhex(p/'PumpBoard_EEPROM_Backup.hex'),0,1024)
  self.assertEqual(d[0x7e00:],o[0x7e00:]);self.assertEqual(e,b'\xff'*1024)
 def test_bundle(self):
  d=b'\x0c\x94'+b'\xff'*(LIMIT-2); b=package(3,d)
  self.assertEqual(b[:8],b'PUP7\x03\0\0\0');self.assertEqual(struct.unpack('<II',b[8:16]),(LIMIT,zlib.crc32(d)));self.assertEqual(b[16:],d)
  with self.assertRaises(ValueError):package(3,d[:-1])
  with self.assertRaises(ValueError):package(1,b'\0'*1024)
  self.assertEqual(package(2,b'\xe9'+b'\0'*1023)[4],2)
 def test_verify_pup(self):
  d=package(3,b"\x0c\x94"+b"\xff"*(LIMIT-2));self.assertEqual(verify(d,"pump.pup")["role"],"pump")
  for broken in (d[:-1],d[:20]+bytes([d[20]^1])+d[21:],b"FAIL"+d[4:]):
   with self.assertRaises(ValueError):verify(broken,"bad.pup")
 def test_hex(self):
  with tempfile.TemporaryDirectory() as td:
   p=pathlib.Path(td)/'test.hex'; d=b'\x0c\x94'+bytes(range(254));writehex(p,d)
   self.assertEqual(area(readhex(p),0,len(d)),d);self.assertEqual(app(p)[:len(d)],d)
   with self.assertRaises(ValueError):area(readhex(p),1,256)
   p.write_text(p.read_text().replace(':10000000',':10000001',1))
   with self.assertRaises(ValueError):readhex(p)
 def test_frame(self):
  self.assertEqual(crc16(b'123456789'),0x4b37)
  for offset in range(0,LIMIT,16):
   f=frame(3,offset,bytes(range(16))); self.assertEqual(len(f),24);self.assertEqual(int.from_bytes(f[2:4],'little'),offset);self.assertEqual(int.from_bytes(f[22:],'little'),crc16(f[:22]))
if __name__=='__main__':unittest.main(verbosity=2)
