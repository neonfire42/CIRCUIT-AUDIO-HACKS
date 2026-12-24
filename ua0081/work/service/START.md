# Circuit Tracks 4486 stereo capture service

Offline prototype. No firmware update, device writes or installed hooks.
Use sh check.sh for the complete test suite (macOS Clang and Python 3).
Optional: python3 verify_map.py base.bin and sh check.sh base.bin with
the decoded reference application. Compile service.c alone for the latest
stereo worker. Earlier integration notes apply to their individual modules.

## Scheduling and ownership

Stock 0801D5D4 acquires the DSP semaphore, calls 08021392 at 0801D5D8
and releases it inline. The tail at 080213AA branches to 08028382.
This is a candidate service location only. Preserve the original continuation.
The worker must never acquire the same semaphore again. The confirmed
call path does not establish service frequency or real-time CPU headroom.
See https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/tools/build_sc14.py

Feed initialization requires a zeroed Worker, a bound Engine and serialized
USB critical sections. Never hold a USB lock during the SPI transfers.
RUN and IDLE implement producer restart. Four 43-word payloads are stored
at 64-word strides. Stop, reset and startup must be coordinated with the
DSP. DSP addresses and register preservation remain provisional. The
stock read and write wrappers do not detect physical bus errors.

## What passed

vectors.py models the packed DSP instructions to create 1024 test blocks.
service_test.c repeats those blocks during 60 seconds of simulated events.
One service call is omitted every 37 ms. The reader can process up to two
blocks per call. Of 90000 blocks, 89999 were consumed. 5759616 individual
PCM samples reached simulated USB, 320 were queued and 64 remained in
the final DSP slot. A separate forced overflow caused a producer reset.
A stream restart between reads prevented the second block from entering
the replacement stream. These tests have no real SPI or CPU delay.
timing.py remains the older, separate two-slot sensitivity model.

Do not combine the Clock diagnostic with this code by appending binaries.
The DSP program and mailbox require validated memory placement, reset,
interrupt and task scheduling. No live stereo, multitrack or playback path
has been verified on hardware.
