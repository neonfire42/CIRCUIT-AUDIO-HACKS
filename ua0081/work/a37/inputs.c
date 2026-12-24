/* Host model only. Serialize control, packet and block calls.
   Planar samples are raw 24-bit two's complement in low 24 bits.
   No device addresses or assumptions about physical DSP layout. */
#include "../v08/tracks_usb.c"
typedef struct { uint32_t mono[2][32]; } InputBlock;
enum Source { ANALOG, USB_MUTED, USB_AUDIO };

enum Source select_inputs(Device *d, InputBlock *inputs) {
    /* Caller supplies the existing analog block. */
    if (!d->play) return ANALOG;
    int16_t pcm[64];
    int valid = render32(d, pcm);
    for (unsigned i=0; i<32; ++i) {
        inputs->mono[0][i] = (uint32_t)(uint16_t)pcm[2*i] << 8;
        inputs->mono[1][i] = (uint32_t)(uint16_t)pcm[2*i+1] << 8;
    }
    return valid ? USB_AUDIO : USB_MUTED;
}
