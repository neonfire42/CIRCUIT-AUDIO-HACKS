"""Assemble the stock-compatible MIDI diagnostic dispatcher in memory."""
import os
from pathlib import Path
import runpy
import struct
from arm_layout import require


def assemble_diagnostic(status,extra_commands=()):
    observe=Path(__file__).resolve().parent.parent/'observe'
    original_dir=Path.cwd()
    try:
        os.chdir(observe)
        src=Path('observe2.s').read_text()
        require(src.count('\npass:')==1)
        commands=(83,84,85,*extra_commands)
        tests=''.join(f' cmp r5,#{command}\n beq query_audio\n' for command in commands[:-1])
        tests+=f' cmp r5,#{commands[-1]}'
        src=src.replace('\npass:',f"""
{tests.rstrip()}
 bne pass
query_audio:
 mov r1,r5
 sub sp,#80
 add r4,sp,#8
 mov r0,r4
 ldr r3,={status:#x}
 blx r3
 mov r7,r0
 b send
pass:""")
        diag=runpy.run_path('observe2.py',init_globals={'assembly':src.encode()},run_name='combined_diagnostic')
        require(struct.pack('<I',status) in diag['code'])
        return diag
    finally:
        os.chdir(original_dir)
