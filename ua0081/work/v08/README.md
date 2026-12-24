# Circuit Tracks USB audio experiment 0.8

Source only. No firmware image, bootloader commands or device writes.
Run `sh test.sh` with Clang. Build tracks_usb.c alone (it includes tracks_duplex.c).
CAP=2 or 8 selects the capture width at compile time. Playback is stereo.
48 kHz, signed 16-bit little endian. Eight stems replace the stereo mix.

## Proposed integration

1. Read the original configuration. On macOS read_config.c tries to retrieve the
   cached descriptor without claiming MIDI. Build with
   `clang read_config.c -framework IOKit -framework CoreFoundation -o read_config`.
   The managed session returned 0xe00002be (kIOReturnNoResources). No real descriptor was obtained.
2. extend_config needs a writable copy with 182 extra bytes. It assumes one
   AudioControl interface and one MIDIStreaming interface with a bulk endpoint per direction (numbers 1 through 5). Store the returned Ports in Device.ports before enabling streams.
   It rejects other layouts. Validate the entire descriptor before integration.
3. Route SET_INTERFACE for 3 and 4 to set_alt, implement GET_INTERFACE in
   the driver, and preserve existing MIDI handling. Use the returned capture IN, playback OUT and feedback IN addresses. Send feedback every 8 ms. Use a
   zeroed Device, use record32 for capture, serialize accesses.
   Provide a 32-frame interleaved capture block, and use render32 for playback.
   Flush endpoints on reset. Handle dropped transfers and resync in the driver.
4. Verify the actual USB peripheral and FIFO map. Build 4486 appears to use OTG_HS (1024 words). With OTG_FS the 320-word
   pool is tight. Eight channels require 196 transmit words for one maximum
   packet, before MIDI, feedback, EP0 or receive buffers. Start with stereo.
5. Measure SPI read and write times under sequencer load. A 32-frame block
   lasts 666.7 us. Budget 64 reads and 64 writes for stereo or 256 reads
   and 64 writes for stems, plus existing traffic. The community project
   documents DMA for DSP loading. Continuous bidirectional DMA is unverified.

CHECK exercises a synthetic descriptor layout, alternate settings, basic
feedback, priming, 25 synthetic MIDI endpoint pairs, 100 restarts per pair, overflow, malformed playback packets and 100 playback gaps of 12 ms per build. Short gaps can still cause discontinuities. Silence during re-priming does not repair lost samples. TEST runs the underlying transport independently
for 10 simulated minutes per scenario. Neither tests host enumeration, live
USB timing, MIDI operation, audio quality, or DSP routing.

References: USB-IF Audio 1.0 https://www.usb.org/sites/default/files/audio10.pdf
and https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/docs/NOTAS.md

## Build 4486 findings

Run python3 verify.py dumpCT_flash_0x08000000.bin ram_dump_firmware_0x08037988.bin
using Firmware-Analysis files from https://github.com/userx14/circuittracksreverseengineering/tree/d6aec9fc9d975d65f54ed5ca16c096227e6974ab
No vendor firmware or snapshots are bundled. The app hash comes from
https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/stock/SHA256SUMS.txt
The verified static MIDI template has an interface association descriptor.
The extension adds another association for the audio control and two streams.
The 276-byte result needs a 16-bit total length throughout the USB driver.

DSP write path 0x080291E0 calls 0x0803BAA2. The RAM pointer chain leads
to SPI2. Its initialization record suggests BR=2 (divide by 8). APB1 at
30 MHz is from the hardware diagnostics in CIRCUIT-HACKS-RC docs/NOTAS.md.
This is an estimate, not a live register or logic analyzer measurement.
At 3.75 MHz, 32 frames allow 312.5 bytes before stalls and command overhead.
Two 3-byte transactions per sample for stereo reads need 384 bytes.
Packed stereo PCM16 in both directions needs 256 bytes if serialized.
Eight capture channels alone require 512 bytes. Check for a higher safe
transfer rate or a separate data path before pursuing eight-channel capture.

## 0.6 stereo bridge experiment

Use bridge.c as the single translation unit for this experiment. The C model
stands in for DSP packing and unpacking. Each direction uses 45 24-bit words:
marker A5 and 16-bit sequence, 128 PCM bytes plus one zero, two 12-bit
Fletcher sums. PCM is interleaved L/R signed little endian. Convert the
stock read return to right-aligned 24-bit words before decoding. Reset Link
on stream reset. Tests exercise capture and playback separately for 60 s each.
No DMA is configured. No DSP code or real-time clock is running.

Build 4486 read at 0x08029344 branches to 0x08029504, which calls the
three-byte exchange twice, then waits and releases the DSP. At estimated
3.75 MHz and 48 kHz, the 32-frame deadline is 666.67 us.
- Unpacked stereo capture, 64 x 6 bytes: 819.2 us.
- Packed stereo capture via 45 stock reads: 576 us. Only 90.67 us left
  for all waits, polling, scheduling, buffer ownership and other bus users.
- Proposed single burst with one extra 24-bit command: 294.4 us per direction.
  Two sequential bursts: 588.8 us. This is an optimistic lower bound.

Next gate: establish a DSP-side double buffer and block-read protocol, then
time repeated reads under sequencer load. Confirm byte order, stable ownership,
no missed deadlines and no audio or MIDI dropouts. Existing program-load DMA
does not establish DSP-to-ARM streaming. See NXP DSP56724RM chapter 10.

## 0.7 two-slot snapshot experiment

Run sh test.sh. Run python3 capture.py capture.lst for a text listing.
No installation, SPI driver, DSP firmware hook or flashable image is provided.
The emitter uses DSP56300 encoding patterns for absolute moves, JSET, JMP
and RTS. The limited interpreter tests the intended semantics only. Check
encoding, register hazards, interrupt safety, stack depth and timing with an
independent DSP emulator before hardware use. No emulator was available here.

The proposed tap reads 32 interleaved frames from X:2E10 before compression
assuming a 32-frame block. The actual gain, timing and channel order require
measurement. P:3000 and X:3D80 onward are placeholders. Check for collisions
and reserve these regions before integration. The producer must be nonreentrant.
Initialize NEXT, both READY flags, OVERRUN and Reader to zero while paused.
Each slot holds 64 raw 24-bit words. DSP publishes READY last. ARM clears it
only after reading every word. Retry failed reads. On ambiguous writes stop
and reset both sides together. OVERRUN stays set until a coordinated reset.
The reader expects right-aligned values, unlike the stock left-aligned return.
Discard partial output on error. Feed no data to USB until scaling is verified.

This is a snapshot diagnostic, separate from the packed bridge. Reading 65
words with two 3-byte exchanges each costs at least 832 us at 3.75 MHz
before acknowledgment, exceeding the 666.7 us deadline. Double buffering
cannot solve this. Next test should compare a known waveform captured at
low duty cycle with the analog output, then measure a burst transfer path.

Source references for the capture location and instruction encodings:
https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/tools/sampler_dsp.py
https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/tools/dsp56.py
https://github.com/dsp56300/dsp56300/blob/main/source/dsp56kEmu/opcodeinfo.h

## 0.8 packed stereo capture

Run sh test.sh. packed.py replaces capture.py's raw emitter for this test.
Use packed_reader.c as a single translation unit with CAP=2 only. The 43-word
payload is big-endian interleaved PCM16 plus one zero byte, distinct from
the older 45-word experiment. No checksum or sequence number is included.
Each 24-bit sample loses its low eight bits. Verify actual scaling before use.
The routine also uses X:3D85 and 3D86. CCR is clobbered. No safe call site
or memory reservation has been established. All addresses are provisional.

decode.py checks fields against a small model based on the opcode formats at
https://github.com/dsp56300/dsp56300/blob/main/source/dsp56kEmu/opcodeinfo.h
The 875 emitted instructions were also compared against the corresponding
external bit patterns. This is not execution on an independent emulator.
vectors.py produces 1024 blocks covering every PCM16 bit pattern. The C
reader test consumes them through simulated SPI callbacks and checks USB
bytes in sequence, leaving 352 samples in the queue. Packet requests use
a fill threshold rather than real-time scheduling.

At estimated 3.75 MHz, 44 reads (including READY) and a six-byte ACK take
576 us per 666.67 us block on the wire. Just 90.67 us remains, about 2 us
per operation for all overhead combined. No burst, DMA, control traffic,
deadline or timing validation is implied. Check OVERRUN separately while
testing. Reset both ends if the sticky flag is set or ACK state is uncertain.
