# Circuit Tracks USB audio experiment 0.4

Source only. No firmware image, bootloader commands or device writes.
Run `sh test.sh` with Clang. Build tracks_usb.c alone (it includes tracks_duplex.c).
CAP=2 or 8 selects the capture width at compile time. Playback is stereo.
48 kHz, signed 16-bit little endian. Eight stems replace the stereo mix.

## Proposed integration

1. Read the original configuration. On macOS read_config.c tries to retrieve the
   cached descriptor without claiming MIDI. Build with
   `clang read_config.c -framework IOKit -framework CoreFoundation -o read_config`.
   The managed session returned 0xe00002be (kIOReturnNoResources). No real descriptor was obtained.
2. extend_config needs a writable copy with 174 extra bytes. It assumes one
   AudioControl interface and one MIDIStreaming interface with a bulk endpoint per direction (numbers 1 through 5). Store the returned Ports in Device.ports before enabling streams.
   It rejects other layouts. Validate the entire descriptor before integration.
3. Route SET_INTERFACE for 3 and 4 to set_alt, implement GET_INTERFACE in
   the driver, and preserve existing MIDI handling. Use the returned capture IN, playback OUT and feedback IN addresses. Send feedback every 8 ms. Use a
   zeroed Device, use record32 for capture, serialize accesses.
   Provide a 32-frame interleaved capture block, and use render32 for playback.
   Flush endpoints on reset. Handle dropped transfers and resync in the driver.
4. Verify the actual USB peripheral and FIFO map. With OTG_FS the 320-word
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
