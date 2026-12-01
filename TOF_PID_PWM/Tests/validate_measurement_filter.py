"""Exercise firmware measurement filters as Cortex-M0 code, no physical sensor.
Usage: python Tests/validate_measurement_filter.py [dependency-directory]
"""
from pathlib import Path
import subprocess, sys, tempfile
if len(sys.argv) > 1:
    sys.path.insert(0, sys.argv[1])
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC
from elftools.elf.elffile import ELFFile
root = Path(__file__).resolve().parents[1]
gcc = 'C:/Infineon/Tools/DAVE IDE/450/eclipse/ARM-GCC-49/bin/arm-none-eabi-gcc.exe'
base = [gcc, '-mcpu=cortex-m0', '-mthumb', '-std=gnu99', '-Wall', '-Wextra', '-Werror', '-DXMC1404_Q040x0200']
for folder in ['.', 'Dave/Generated', 'Libraries', 'Libraries/OLED', 'Libraries/UART',
               'Libraries/XMCLib/inc', 'Libraries/CMSIS/Include', 'Libraries/CMSIS/Infineon/XMC1400_series/Include']:
    base += ['-I', str(root / folder)]
subprocess.run(base + ['-fsyntax-only', str(root / 'main.c')], check=True)
variants = [(1, 1, 1), (1, 64, 1), (1, 128, 1), (1, 256, 1), (0, 64, 1), (0, 64, 4)]
with tempfile.TemporaryDirectory(prefix='measurement-filter-') as tmp:
    for mode, weight, window in variants:
        output = Path(tmp) / 'filter.elf'
        defines = [f'-DTOF_USE_IIR_FILTER={mode}', f'-DTOF_IIR_WEIGHT={weight}', f'-DTOF_MEAN_WINDOW_SIZE={window}']
        subprocess.run(base + defines + ['-O1', '-ffunction-sections', '-fdata-sections', '-nostdlib',
                          str(root / 'Tests/measurement_filter_test.c'), '-lgcc',
                          '-Wl,--gc-sections,-e,measurement_filter_test,-Ttext=0x10000,-Tdata=0x20000000',
                          '-o', str(output)], check=True)
        cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        cpu.mem_map(0x10000, 0x20000)
        cpu.mem_map(0x20000000, 0x10000)
        with output.open('rb') as f:
            elf = ELFFile(f)
            entry = elf.header['e_entry']
            for seg in elf.iter_segments():
                if seg['p_type'] == 'PT_LOAD' and seg['p_filesz']:
                    cpu.mem_write(seg['p_vaddr'], seg.data())
        cpu.reg_write(UC_ARM_REG_SP, 0x2000FFF0)
        cpu.reg_write(UC_ARM_REG_LR, 0x2F001)
        cpu.emu_start(entry | 1, 0x2F000, count=80000000)
        assert cpu.reg_read(UC_ARM_REG_PC) == 0x2F000, f'Emulation timeout: {mode, weight, window}'
        assert cpu.reg_read(UC_ARM_REG_R0) == 0, f'C assertion line {cpu.reg_read(UC_ARM_REG_R0)}: {mode, weight, window}'
        print(f'PASS filter: IIR={mode}, weight={weight}/256, mean window={window}', flush=True)
    for defines in [['-DTOF_USE_IIR_FILTER=2'], ['-DTOF_IIR_WEIGHT=0'], ['-DTOF_IIR_WEIGHT=257']]:
        result = subprocess.run(base + defines + ['-fsyntax-only', str(root / 'main.c')], capture_output=True)
        assert result.returncode != 0, f'Invalid configuration accepted: {defines}'
print('PASS startup, weighting, signed steps, error hold, 1mm convergence, range extremes, selection and configuration guards')
