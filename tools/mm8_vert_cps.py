#!/usr/bin/env python3
"""Install the MM8 SLUS-00453 Vert+ tile-run continuations after emission."""
import re
from pathlib import Path

paths = list(Path('generated').glob('SLUS_004.53_full_*.c'))
marker = 'extern uint32_t mm8_vert_column_run(struct CPUState *, int);'
for path in paths:
    text = path.read_text()
    if '0x800F9998u;  /* jal link before delay slot */' not in text:
        continue
    if marker in text:
        break
    for link, first in [('9998', 1), ('99B4', 0)]:
        pattern = (rf'(cpu->gpr\[31\] = 0x800F{link}u;[^\n]*\n.*?)'
                   r'psx_check_interrupts_at\(cpu, 0x800F99F8u\);\n'
                   r'    cpu->pc = 0x800F99F8u; return;  /\* CPS jal -> 0x800F99F8 \*/')
        patch = (rf'\g<1>const uint32_t mm8_run_{first} = mm8_vert_column_run(cpu, {first});\n'
                 rf'    psx_check_interrupts_at(cpu, mm8_run_{first});\n'
                 rf'    cpu->pc = mm8_run_{first}; return;')
        text, count = re.subn(pattern, patch, text, flags=re.S)
        if count != 1:
            raise SystemExit(f'{path}: expected one guest JAL with link 800F{link}; found {count}')
    # Insert after the generated include list has declared struct CPUState.
    text = text.replace('void func_800F98D8(', marker + '\nvoid func_800F98D8(', 1)
    if marker not in text:
        raise SystemExit(f'{path}: missing tile renderer declaration')
    path.write_text(text)
    break
else:
    raise SystemExit('MM8 Vert+: no generated tile renderer found')
