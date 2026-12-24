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
