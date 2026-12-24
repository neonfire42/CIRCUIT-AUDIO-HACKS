# Circuit Tracks 4486 | SPI clock and recording experiments

No release of live USB audio is included. Do not flash your primary unit.
Read clock/README.txt before considering any hardware trial. The Clock image
is a USB MIDI diagnostic with two fixed register queries, timing and a
10.67 ms stereo snapshot. It cannot enumerate as an audio device. The stock
image matches the community reference hash. Physical recovery is untested.
From clock/ run sh run_checks.sh. Use a copy for development.

## Why the timing estimate changed

In the stock application, 08029268 calls 0803BADA with the slow selection;
080292B0 calls 0803BAD6 for the fast selection. The selector at 080233DE
caches the mode at 20000314 + 18 hex. Mode 1 selects 0 in the SPI BR field
via 08023402 and 080379A0, giving divide by two. Mode 0 selects 0x20,
divide by 32. The earlier divide-by-eight estimate came from an initial
configuration record. The public RAM snapshot contains 01 at offset 32C.
The 15 MHz estimate assumes 30 MHz APB1. Neither was measured on your unit.
Public snapshot: https://github.com/userx14/circuittracksreverseengineering/tree/d6aec9fc9d975d65f54ed5ca16c096227e6974ab/Firmware-Analysis
Register definitions: https://github.com/STMicroelectronics/cmsis-device-f7/blob/master/Include/stm32f745xx.h

## Separate offline audio path

From audio/ run sh check.sh. feed.c is the stereo translation unit.
Tests replay 1024 DSP model blocks cyclically over 60 simulated seconds.
The C worker reads overrun, ready, 43 packed words, then acknowledges.
Inject read24 and ack under DSP service serialization. USB critical sections
must be short. Reset producer and reader together at each session change.
The primitive DSP encoder assumes dead condition flags, provisional addresses
and normal scaling. Actual hardware bindings, IRQ fences and DSP initialization
are incomplete. No application hooks are installed by these tests.

timing.py is a distinct sensitivity test. All 46 operations are charged six
wire bytes. The model adds 30 us every 17th block and varies extra per-operation
cost. It excludes real interrupt contention, other DSP traffic and playback.
At 15 MHz, the wire alone takes 147.2 us out of 666.67 us. At 10 us added
per operation there were no simulated drops. At 12 us there were 4411.
This is not evidence that actual processing fits. The 44-read diagnostic
omits the extra status check, ACK, conversion and scheduling.
