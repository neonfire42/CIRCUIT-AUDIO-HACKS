Circuit Tracks 1.2.1 build 4486 | Clock engineering test
UNTESTED ON HARDWARE. DO NOT FLASH A DEVICE YOU RELY ON.
Only for Circuit Tracks. No boot, audio, host or recovery test on hardware.
Failure could cause hangs, failed boot, project loss or unexpected levels.
Before hardware testing use a spare unit, disconnect monitors, back up all
projects and packs, and confirm recovery with Novation. Stock SysEx is
included for reference. Recovery is not guaranteed.
https://support.novationmusic.com/hc/en-gb/articles/360019538120-Updating-Circuit-Tracks-Firmware

Tracks4486-Clock.syx is a diagnostic application update. It exports
512 stereo frames (10.67 ms at nominal 48 kHz) through USB MIDI SysEx.
It does not implement USB Audio Class, live recording, stems or playback.
Tracks4486-Stock.syx matches the published stock hash. Both were built
from the verified application portion of a public flash dump. Neither
contains the bootloader. No update is sent by the included software.

Open Capture.html and select Test with synthetic data for an offline demo.
Hardware capture requires this build running, Web MIDI and SysEx permission.
Close other MIDI clients, play a sustained note and press Capture over USB
MIDI. The expected result is a waveform and downloadable WAV.

DSP P:274 calls appended code, preserving X0 at X:33F1 and restoring R1.
X:33F0 tracks 16 blocks of 32 pre-compressor stereo frames from X:2E10.
X:3400..37FF stores raw words. Only the high 16 bits are exported. RAM
ownership, timing, gain, SysEx port index and semaphore use are unverified.
Uninitialized state may trigger an internal capture at boot.
96-byte requests F0 7D 43 41 command, zero padding, F7. 64 starts capture.
0..63 read 16 sample words each. Replies F0 7D 43 42 command status,
three 7-bit groups per word, F7. Status 1 means busy. Use one client.

Rebuild in an isolated copy with Python 3 and Clang. This rewrites both
.syx files in the current directory. Test without Python optimization.
clang -target arm-none-eabi -c handler.s -o handler.o
python3 build.py Tracks4486-Stock.syx
python3 test.py
Tests check structure and a DSP subset model, not ARM execution.

References for stock image, hashes, DSP and MIDI router:
https://github.com/userx14/circuittracksreverseengineering/tree/d6aec9fc9d975d65f54ed5ca16c096227e6974ab
https://github.com/Ghillermo/CIRCUIT-HACKS-RC/blob/main/stock/SHA256SUMS.txt
https://github.com/Ghillermo/CIRCUIT-HACKS-RC/tree/main/tools
build_sc16.py, build_sc17.py, masterfx_dsp.py, rdiag.py and ct_fw.py.

Timing probe revision
After the 512-frame transfer, Capture.html requests eight timing samples.
Command 65 measures 44 repeated DSP status reads using DWT CYCCNT only if
already enabled. It does not enable debugging or change processor clocks.
Status 1 means unavailable. A result contains five little-endian 7-bit
groups. The 120 MHz conversion is an assumption. Interrupts are included.
Neither data unpacking nor an acknowledgement nor USB service is included.
Short results alone cannot prove sustained operation. No measurements
from a physical unit have been collected. The new DSP guard ignores most
uninitialized states but is not an initialization routine.
Run node check_host.js to replay a simulated capture in memory.
Run python3 descriptor_test.py with Clang to verify the separate descriptor
experiment. The original getter at 0x0805B57A loads 94 into r1 and stores
a halfword. The proposed 276-byte configuration needs a wider immediate.
The test compiles a separate getter and checks endpoint sizes; none of
that code is in the firmware. No UAC endpoints are enabled.

Offline validation suite (no hardware access)
Run sh run_checks.sh in this folder on macOS with Python 3, Node and Clang.
It uses a temporary directory and checks both hashes before and after rebuilding.
thumb_test.py interprets the specific Thumb subset in the SysEx image. It
models semaphore, DSP read/write, counter and router calls with test doubles.
test.py models the DSP capture separately. integration.js passes simulated
DSP memory through the packaged handler model and the real Capture.html
decoder in Node. Synthetic timing values do not represent device measurements.
The checks cannot confirm board memory ownership, USB enumeration, boot,
recovery, sustained throughput, hardware timing or the actual stock call ABI.

Clock revision: command 66 reads SPI2_CR1, 67 reads RCC_CFGR. The five
7-bit response groups describe a register value. No arbitrary address is
accepted. Capture.html queries both before starting the snapshot. The
frequency shown assumes HCLK = 120 MHz; divider bits are not a frequency
measurement. The timing test still measures 44 status reads only. There is
no live feed in the SysEx image. The separate audio directory is offline.
