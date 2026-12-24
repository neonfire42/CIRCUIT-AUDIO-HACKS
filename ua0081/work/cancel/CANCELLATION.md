# Circuit Tracks 4486 USB cancellation experiment

Source only. No flashable image or installed hooks. Compile cancel.c alone
for the current prototype. Run sh check.sh with Clang. An optional first
argument is a decoded 4486 application binary. Run python3 verify_map.py
on that binary to check 33 branch sites separately.

The model follows the STM32F7 OTG endpoint stop sequence in
https://github.com/STMicroelectronics/stm32f7xx-hal-driver/blob/master/Src/stm32f7xx_ll_usb.c
and the register fields in
https://github.com/STMicroelectronics/cmsis-device-f7/blob/master/Include/stm32f745xx.h

The stock RX handler reads GRXSTSP at 080387B8. Unlike a blocking HAL
stop, this candidate leaves all queue reads to that handler. Serialize
engine_setup, engine_irq and engine_poll; run ep0_begin for every SETUP.
Check progress even when no USB traffic arrives. A pending OUT cancellation
can pause all OUT endpoints until released, including MIDI. The model refuses
to take over another owner's pause. Check that the platform timer remains
available during disconnect and that the peripheral is powered during cleanup.
Call engine_retire before clock gating. Reinitialize after faults.

The hardware binding requires a real drained callback. It must establish
that no old receive entries, interrupt service or software callback can later
reach a reused endpoint. No such guarantee is established here. Do not
substitute a function returning true. The register tests supply synthetic
enable, disable, pause and pending bits; they cannot validate physical
timing, interrupt scheduling, late NAK assertion or bus reset behavior.
The stock firmware does not invoke this code. A verified binding, live DSP
transport and hardware tests remain necessary.
