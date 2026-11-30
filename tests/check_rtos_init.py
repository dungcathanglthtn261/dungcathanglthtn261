"""Run MX_FREERTOS_Init from the complete ELF with the real kernel/heap.

Requires unicorn; no HAL/FreeRTOS mocks. Does not start the scheduler or model
peripherals. Checks that the mutex and all five application tasks are allocated.
"""
import argparse
from pathlib import Path
import struct
import subprocess

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--nm', default='arm-none-eabi-nm')
    args = parser.parse_args()
    symbols = {}
    for line in subprocess.check_output([args.nm, str(args.elf)], text=True).splitlines():
        parts = line.split()
        if len(parts) == 3:
            symbols[parts[2]] = int(parts[0], 16)
    cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    cpu.mem_map(0x08000000, 0x10000)
    cpu.mem_map(0x20000000, 0x5000)  # STM32F103C8: exactly 20 KiB SRAM
    cpu.mem_map(0x10000, 0x1000)  # return sentinel, outside the firmware
    cpu.mem_map(0xE000E000, 0x2000)  # NVIC accessed by kernel critical sections
    data = args.elf.read_bytes()
    header = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    for i in range(header[10]):
        kind, offset, virtual, physical, size, memory, flags, align = struct.unpack_from(
            '<IIIIIIII', data, header[5] + i * header[9])
        if kind == 1 and size:
            cpu.mem_write(virtual, data[offset:offset + size])
    cpu.reg_write(UC_ARM_REG_SP, 0x20005000)

    def call(name):
        cpu.reg_write(UC_ARM_REG_LR, 0x10001)
        cpu.emu_start(symbols[name] | 1, 0x10000, timeout=5000000)
        if cpu.reg_read(UC_ARM_REG_PC) != 0x10000:
            raise AssertionError(f'{name} did not return (Error_Handler/assert/hang)')
        return cpu.reg_read(UC_ARM_REG_R0)

    call('MX_FREERTOS_Init')
    for name in ['systemDataMutexHandle', 'buttonTaskHandle', 'sensorTaskHandle',
                 'controlTaskHandle', 'displayTaskHandle', 'uartTaskHandle']:
        address = struct.unpack('<I', cpu.mem_read(symbols[name], 4))[0]
        assert 0x20000000 <= address < 0x20005000, f'{name} missing: {address:#x}'
        print(f'PASS {name}: {address:#010x}')
    free = struct.unpack('<I', cpu.mem_read(symbols['xFreeBytesRemaining'], 4))[0]
    assert free > 0, 'FreeRTOS heap exhausted'
    print(f'PASS real FreeRTOS allocations; remaining heap: {free} bytes')


if __name__ == '__main__':
    main()
