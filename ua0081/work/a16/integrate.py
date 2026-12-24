"""Assemble 4486 USB hooks in memory. No device transport or update output."""
from layout import slot,BASE,dsp,app,stock,combined,symbols,word,require,arm,code
import struct,json,hashlib
from pathlib import Path
from integration_hooks import apply_hooks,branch

image,changes,report=apply_hooks(stock,combined,slot,arm,code,symbols,BASE,dsp)
(Path('integration.json')).write_text(json.dumps(report,indent=2))
print('Assembled',len(changes),'ARM redirects in memory. State remains unbound.')
print(report['dsp'])
