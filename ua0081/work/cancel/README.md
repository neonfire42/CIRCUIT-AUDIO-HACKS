# Tracks USB stream control experiment

Run `sh check.sh` with Clang. The tests use mock endpoints. The script also
compiles freestanding Cortex-M7 objects. For sanitizer checks repeat with
`clang -O1 -DCAP=2 -fsanitize=address,undefined control_test.c -o check && ./check`
and CAP=8. No firmware image or USB device access is included.

In build 4486 the configuration getter at 0x0805b57a returns the descriptor
at 0x08059a90 and stores 94 as the length. The replacement needs 276 bytes.
The two pointer entries at 0x0805a46c and 0x0805a470 reference that getter.
These facts do not identify the physical endpoint driver or its call ABI.

Integrate stream_control.c as one translation unit. Zero Control, populate
dev.ports via extend_config, install open_iso and drain_close, then call
configure on configuration and reset events. Only activate after the correct
alternate descriptors are installed. Calls must be serialized. The driver
must retain epoch[0] for capture or epoch[1] for playback and feedback when
submitting transfers. Pass that saved token on completion. Endpoint 0,
standard status, and MIDI remain owned by the platform driver. The audio
code supplies silence when capture is priming or starved. This can hide a
producer failure; verify a known input waveform in hardware testing.

Outstanding work includes a verified driver binding, FIFO reservations,
transfer submission and completion, reset/interrupt synchronization,
real-time DSP sample routing, and physical enumeration and timing checks.
The earlier Probe image remains a USB MIDI diagnostic only.

## Build 4486 board adapter

board.c includes the entire stack. Build with TARGET_4486 for the proposed
Thumb function pointers. Do not use those addresses for other versions.
Run python3 verify_map.py with a decoded stock application .bin as argument.
The verifier checks the known hash and 11 branch targets. It never patches.
check.sh also exercises mock hardware under AddressSanitizer and UBSan.
The address map is inferred from the hash-matched stock image. Verifying
branch destinations cannot establish callback contracts or device behavior.

The OTG_HS handle at 0x20004D44 points at controller 0x40040000 during
initialization. The USB device structure references the peripheral handle at
offset 0x298. Low-level routines (even addresses before Thumb bit):
open 08024668, close 080246A8, flush 080246C4, send 08024754,
receive 08024770, TX FIFO sizing 08038B04. RX sizing is at 08038B42.
Stock initialization calls the setters at 08024608 through 08024628.

32-bit FIFO words, capacity 1024 per STM32F745 datasheet section 3.34:
https://www.st.com/resource/en/datasheet/stm32f745ig.pdf

Profile       RX    EP0   MIDI IN   Capture IN   Feedback IN   Total
Stock         512    16     384        32             0          944
Stereo        512    16     384        64            16          992
Eight         512    16     256       208            16         1008

The stock third pool is TX2; its current owner remains unverified. EP2
and EP3 must be exclusive to audio in the active configuration. Avoid
storage mode. Check dynamic allocation, DMA reservations, latency, data
cache policy and MIDI stress before using either layout. Capture fits a
single maximum packet per FIFO. This does not prove streaming throughput.

Board must start zeroed. Set handles and callbacks, allocate before USB
activation, then configure. Serialize all operations. The caller must save
the token for every submission and associate it with its own completion.
Failed transfers require shutdown and reinitialization. Actual IRQ routing,
completion tagging and endpoint-zero handling remain unimplemented. This
archive has no flash image and does not modify the Probe diagnostic.
