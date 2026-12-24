"""Execute the two A15 MSP entry paths from a packaged image in a Thumb subset."""
import hashlib
import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'live' / 'clock'))
from build import unpack

APP = 0x08010000
STOCK_MSP = 0x20050000
CAPTURE_MSP = 0x2004f600
LATCH = 0x20006a54
VTOR = 0xe000ed08
SYSTEM_INIT = 0x0801bc78
SCHEDULER_RESUME = 0x0801d9d6


def signed(value, width):
    sign = 1 << (width - 1)
    return (value ^ sign) - sign


def execute(image, entry, msp, memory):
    """Stop at the unmodified stock continuation. No peripheral side effects."""
    registers = [0] * 16
    registers[13] = msp
    pc = entry & ~1
    equal = False
    writes = []

    def half(address):
        return struct.unpack_from('<H', image, address - APP)[0]

    def read_word(address):
        if address in memory:
            return memory[address]
        assert APP <= address <= APP + len(image) - 4
        return struct.unpack_from('<I', image, address - APP)[0]

    for _ in range(40):
        if pc in (SYSTEM_INIT, SCHEDULER_RESUME):
            return pc, registers[13], registers[14], writes
        op = half(pc)
        following = pc + 2
        if op & 0xf800 == 0x4800:  # LDR literal
            address = ((pc + 4) & ~3) + (op & 255) * 4
            registers[(op >> 8) & 7] = read_word(address)
        elif op & 0xf800 == 0x6800:  # LDR word, immediate
            address = registers[(op >> 3) & 7] + ((op >> 6) & 31) * 4
            registers[op & 7] = read_word(address)
        elif op & 0xf800 == 0x6000:  # STR word, immediate
            address = registers[(op >> 3) & 7] + ((op >> 6) & 31) * 4
            assert address == LATCH
            memory[address] = registers[op & 7]
            writes.append((address, memory[address]))
        elif op & 0xfc00 == 0x4000 and (op >> 6) & 15 == 10:  # CMP
            equal = registers[op & 7] == registers[(op >> 3) & 7]
        elif op & 0xf800 == 0x2000:  # MOVS immediate
            registers[(op >> 8) & 7] = op & 255
            equal = (op & 255) == 0
        elif op & 0xff00 == 0x4600:  # MOV register, including LR
            registers[(op & 7) | ((op >> 4) & 8)] = registers[(op >> 3) & 15]
        elif op & 0xff87 == 0x4700:  # BX
            target = registers[(op >> 3) & 15]
            assert target & 1
            following = target & ~1
        elif op & 0xff00 == 0xd100:  # BNE
            if not equal:
                following = pc + 4 + 2 * signed(op & 255, 8)
        elif op & 0xf800 == 0xe000:  # B narrow
            following = pc + 4 + 2 * signed(op & 2047, 11)
        elif op & 0xfff0 == 0xf380 and half(pc + 2) == 0x8808:  # MSR MSP
            registers[13] = registers[op & 15]
            following = pc + 4
        elif op & 0xf800 == 0xf000:  # B.W
            tail = half(pc + 2)
            assert tail & 0xd000 == 0x9000
            s = (op >> 10) & 1
            i1 = 1 ^ s ^ ((tail >> 13) & 1)
            i2 = 1 ^ s ^ ((tail >> 11) & 1)
            displacement = (s << 24) | (i1 << 23) | (i2 << 22) | ((op & 1023) << 12) | ((tail & 2047) << 1)
            following = pc + 4 + signed(displacement, 25)
        else:
            raise AssertionError(f'unsupported instruction {op:04x} at {pc:08x}')
        pc = following
    raise AssertionError('entry did not reach stock code')


def verify_msp(image):
    msp, reset = struct.unpack_from('<II', image)
    assert msp == STOCK_MSP
    assert execute(image, reset, msp, {}) == (SYSTEM_INIT, CAPTURE_MSP, 0x0805c011, [])
    assert execute(image, 0x0801d9cc, CAPTURE_MSP - 64, {VTOR: APP}) == (SCHEDULER_RESUME, CAPTURE_MSP, 0, [])
    alternate_vectors = 0x20000100
    alternate_msp = 0x2004e000
    memory = {VTOR: alternate_vectors, alternate_vectors: alternate_msp, LATCH: CAPTURE_MSP}
    assert execute(image, 0x0801d9cc, CAPTURE_MSP - 64, memory) == (
        SCHEDULER_RESUME, alternate_msp, 0, [(LATCH, 0)]
    )


def main(path):
    report = json.loads(path.with_name('build.json').read_text())
    packet = path.read_bytes()
    assert hashlib.sha256(packet).hexdigest() == report['sysex_sha256']
    image = unpack(packet)
    assert hashlib.sha256(image).hexdigest() == report['sha256']
    verify_msp(image)
    print('A15 reset, scheduler startup and alternate-MSP capture disable paths passed')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
