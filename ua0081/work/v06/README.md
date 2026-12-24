# Circuit Tracks USB audio experiment 0.6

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
