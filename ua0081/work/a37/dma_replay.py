from pathlib import Path
import sys,subprocess,tempfile,io
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'a17'))
from replay import check_ring,SLOTS
pcm=io.BytesIO()
check_ring(SLOTS[:26],pcm)
with tempfile.TemporaryDirectory() as folder:
    exe=Path(folder)/'dma'
    subprocess.run(['clang','-Wall','-Wextra','-Werror','-O2','-fsanitize=undefined,address',str(here/'dma_replay.c'),'-o',exe],check=True)
    subprocess.run([exe],input=pcm.getvalue(),check=True)
