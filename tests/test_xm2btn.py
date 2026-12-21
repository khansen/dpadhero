from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

TOOL = Path('build/xm2btn').resolve()


def module(note=49, channels=10, order=0, packed=True):
    header = (b'Extended Module: ' + b'buttons'.ljust(20) + b'\x1a'
              + b'FastTracker v2.00'.ljust(20)
              + struct.pack('<HI8H', 0x104, 276, 1, 0, channels, 1, 0, 1, 6, 125)
              + bytes([order]) + bytes(255))
    data = bytearray()
    for row in range(64):
        for channel in range(channels):
            hit = row in (0, 8, 16, 32, 48, 56) and channel in (5, 6, 7)
            if packed:
                data.extend([0x81, note] if hit else [0x80])
            else:
                data.extend([note if hit else 0, 0, 0, 0, 0])
    return header + struct.pack('<IBHH', 9, 0, 64, len(data)) + data


class ConverterTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)

    def convert(self, data, *options):
        (self.root / 'music.xm').write_bytes(data)
        return subprocess.run([TOOL, *options, 'music.xm'], cwd=self.root,
                              capture_output=True, text=True, timeout=10)

    def test_invalid_input_leaves_output_alone(self):
        output = self.root / 'result.asm'
        output.write_text('keep')
        data = module()
        for invalid in (b'', data[:200], data[:-1], b'X' + data[1:],
                        module(order=1), module(channels=6)):
            with self.subTest(length=len(invalid)):
                result = self.convert(invalid, '--output=result.asm')
                self.assertEqual(result.returncode, 1, result.stderr)
                self.assertIn('xm2btn:', result.stderr)
                self.assertEqual(output.read_text(), 'keep')

    def test_input_cannot_be_its_own_output(self):
        data = module()
        result = self.convert(data, '--output=music.xm')
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual((self.root / 'music.xm').read_bytes(), data)

    def test_unpacked_notes_match_packed_output(self):
        packed = self.convert(module())
        unpacked = self.convert(module(packed=False), '--output=chart.asm')
        self.assertEqual(packed.returncode, 0, packed.stderr)
        self.assertEqual(unpacked.returncode, 0, unpacked.stderr)
        self.assertEqual(packed.stdout, (self.root / 'chart.asm').read_text())
        self.assertEqual(unpacked.stdout, '')

    def test_simultaneous_buttons_timing_and_direction(self):
        for note, buttons in ((49, 'A0'), (51, 'A3')):
            result = self.convert(module(note, channels=7))
            self.assertEqual(result.returncode, 0, result.stderr)
            lines = ['.db $%02X,$%s' % (delay, buttons) for delay in (0, 8, 8, 16, 16, 8)]
            self.assertEqual(result.stdout.splitlines(), ['.db $07,$00', *lines, '.db $00'])


if __name__ == '__main__':
    unittest.main()
