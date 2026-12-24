from probe import change

def apply(w):
 p=w/'a37/playback.c'
 # Overflow drops newest packet only. Producer never overwrites unread samples.
 # Keep gap signalling for malformed packets, preserving existing recovery there.
 change(p,'p->overflow++;\n        PB_STORE(p->gap,p->gap+1u);','p->overflow++;')
