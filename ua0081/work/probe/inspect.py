import subprocess,tempfile,pathlib
b=open('base.bin','rb').read()
with tempfile.TemporaryDirectory() as tmp:
 p=pathlib.Path(tmp)
 (p/'rom.s').write_text('.syntax unified\n.thumb\n.text\n.thumb_func\napp:\n.incbin "base.bin"\n')
 subprocess.run(['clang','-target','arm-none-eabi','-c',p/'rom.s','-o',p/'rom.o'],check=True)
 out=subprocess.check_output(['xcrun','llvm-objdump','-D','-j','.text','--triple=thumbv7em-none-eabi','--adjust-vma=0x8010000','--no-show-raw-insn',p/'rom.o'])
 open('rom.lst','wb').write(out)
