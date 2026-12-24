from ram_check import audit,BASE as b
import unittest
class Heap(unittest.TestCase):
 def test_public(self):
    self.assertEqual(audit(0x20006a58,0x20044e58,0x20044d68,4140)['shortfall'],3900)
 def test_align(self):
    self.assertEqual(audit(b,b+4,b,5)['shortfall'],4)
    self.assertFalse(audit(b,b+4,b,4)['reservation_verified'])
 def test_invalid(self):
    for p in (b-4,b+1,b+12):
        with self.assertRaises(ValueError):audit(b,b+8,p,4)
if __name__=='__main__':unittest.main()
