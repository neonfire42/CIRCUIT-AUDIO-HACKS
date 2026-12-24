import contextlib,io,json
with contextlib.redirect_stdout(io.StringIO()):
 import test
from thumb_test import run
print(json.dumps([[list(run(k,counter=c,dsp=test.m)[0]) for k in range(66)] for c in [0,1]]))
