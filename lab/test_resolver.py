import unittest
from resolver import resolve, nid, index

class ResolverTest(unittest.TestCase):
    def test_names(self):
        self.assertEqual(nid('_init_env'),'bzQExy189ZI')
        self.assertEqual(nid('atexit'),'8G2LB+A3rzg')
        self.assertEqual(nid('exit'),'uMei1W9uyNo')

    def test_kernel(self):
        tags=[(0x61000049,0),(0x61000045,0)]
        key='188x57JYp0g#A#A'
        self.assertEqual(resolve(tags,lambda _: 'libkernel',{1:key},{})[key]['name'],'sceKernelCreateSema')
        self.assertIsNone(resolve(tags,lambda _: 'libc',{1:key},{})[key]['name'])

    def test_clock(self):
        self.assertEqual(nid("sceKernelUsleep"),"1jfXLRVzisc")
        self.assertEqual(nid('sceKernelGetProcessTimeCounter'),'fgxnMeTNUtY')
        self.assertEqual(nid('sceKernelGetProcessTimeCounterFrequency'),'BNowx2l588E')

    def test_preinit(self):
        self.assertEqual(nid('__stack_chk_guard'),'f7uOxY9mM1U')
        self.assertEqual(nid('sceKernelGetDirectMemorySize'),'pO96TwzOm5E')

    def test_direct(self):
        self.assertEqual(nid('sceKernelAllocateDirectMemory'),'rTXw65xmLIA')
        self.assertEqual(nid('sceKernelMapDirectMemory'),'L-Q3LEjIbgA')

    def test_ids(self):
        self.assertEqual(index('8'),60)
        self.assertEqual(index('6'),58)
        with self.assertRaises(ValueError): index('!')

    def test_unknown_and_scope(self):
        tags=[(0x61000049,0),(0x61000045,0)]
        key='bzQExy189ZI#A#A'
        self.assertIsNone(resolve(tags,lambda _: 'other',{1:key},{})[key]['name'])
        key='XKRegsFpEpk#A#A'
        self.assertIsNone(resolve(tags,lambda _: 'libc',{1:key},{})[key]['name'])
        with self.assertRaises(KeyError): resolve([],str,{1:key},{})
