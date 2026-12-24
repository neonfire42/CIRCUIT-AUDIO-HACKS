"""Decode the combined build's read-only audio status reply, offline."""
import sys,json
from pathlib import Path
REQUEST=bytes.fromhex('f0 7d 43 41 53 f7')
def decode(b):
    if (len(b),b[5] if len(b)>5 else 0) not in ((34,1),(35,2),(36,3),(37,4),(40,5),(50,6),(60,7)) or b[:5]!=bytes.fromhex('f0 7d 43 42 53') or b[-1]!=247 or max(b[1:-1])>127 or max(b[12:33:5])>15:
        raise ValueError("Invalid audio status reply")
    flags='bound advertised dsp_loaded configured recording failed suspended'.split()
    out={name:bool(b[6]&(1<<i)) for i,name in enumerate(flags)}
    out['phase']={0:'boot',1:'waiting',2:'paused',3:'stream',4:'stopped',127:'unbound'}.get(b[7],'unknown')
    for offset,name in zip(range(8,33,5),'blocks usb_submissions service_errors discarded queued_frames'.split()):
        out[name]=sum(b[offset+k]<<(7*k) for k in range(5))
    if b[5]>=2:
        out['spi_mode']=b[33]
        out['stock_fast_mode']=b[33]==0x47
    if b[5]>=3:
        out['startup']={0:'unbound',1:'heap metadata',2:'stack margin',3:'region changed',4:'guard or heap invalid',5:'unexpected latch',6:'initialized'}.get(b[34],'unknown')
    if b[5]>=4:
        out['dsp_check']=('blocked' if b[35]==127 else 'complete' if b[35]==68 else f'{b[35]}/68')
    if b[5]>=5:
        dsp=['overrun before block read','overrun during block read','DSP read failed','invalid DSP ready flag','invalid sample word',
             'DSP acknowledgement failed','USB stream changed during DSP work','audio queue rejected block','invalid DSP idle reply',
             'DSP command failed','DSP idle timeout','DSP ring full, incoming blocks dropped','unsupported or unreadable DSP arithmetic mode']
        usb=['endpoint open failed','endpoint close failed','FIFO flush failed','FIFO allocation failed','USB packet submit failed',
             'no packet available','endpoint stop timeout','endpoint cancel failed','endpoint idle check failed','USB bus reset',
             'USB session ended','USB control transfer failed']
        names={0:'none',**dict(enumerate(dsp,1)),**dict(enumerate(usb,32))}
        for i,key in enumerate(('first_failure','first_dsp_failure','first_usb_failure'),36):
            out[key]=names.get(b[i],f'unknown code {b[i]}')
    if b[5]>=6:
        for offset,key in ((39,'padded_frames'),(44,'largest_dsp_service_gap_ms')):
            out[key]=sum(b[offset+k]<<(7*k) for k in range(5))
    if b[5]>=7:
        for offset,key in ((49,'capture_ms_in_largest_gap'),(54,'stock_worker_ms_in_largest_gap')):
            out[key]=sum(b[offset+k]<<(7*k) for k in range(5))
        out['outside_worker_ms_in_largest_gap']=(out['largest_dsp_service_gap_ms']-
            out['capture_ms_in_largest_gap']-out['stock_worker_ms_in_largest_gap'])
    return out
if __name__=='__main__':
    print(json.dumps(decode(Path(sys.argv[1]).read_bytes()),indent=2))
