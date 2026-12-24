# Build 4486 USB completion prototype

Run `sh check.sh` on macOS with Clang. For the complete prototype compile
irq.c alone. It includes board.c and the underlying control and transport
layers. The individual earlier source files are not separate link units.
CAP=2 or 8 selects the capture width. TARGET_4486 enables address bindings.
There is no flash image or code which writes an interrupt vector.

## Static trace

Run `python3 verify_map.py stock.bin` with the decoded stock application.
This checks its hash, IRQ vector, controller addresses and 25 branch sites.
The roles below are inferred from Thumb disassembly, not confirmed on hardware.

| Stage | Address or path |
| --- | --- |
| OTG HS application vector | 08010174 → 080574D1 (Thumb) |
| IRQ handler | 080574D0 → 080382EA |
| Setup | 08024528 → 08037F54 |
| OUT complete | 08024534 → 08037FC0 → class offset 18 hex |
| IN complete | 08024548 → 0803803C → class offset 14 hex |
| Frame event | 0802455A → 08038166 → class offset 1C hex |
| Reset | 08024562 → 080380F8 |
| OUT byte count | 0802478C → 080389B4 |

The peripheral handle at 20004D44 references the device at offset 400 hex.
The nonzero endpoint paths use the class pointer at device offset 28C hex
and check state 3 at 274 hex. The stock routing must continue to handle
endpoint zero, MIDI, and configurations where the proposed audio endpoints
belong to another function. Only enable this prototype in the intended
audio configuration after verifying endpoint ownership.

## Test boundary

irq_test.c drives mock endpoints for 60,000 frames per profile with a
synthetic ramp in each direction. It checks sample sequence, counts queued
data, exercises duplicate tags, rejects malformed OUT lengths, and injects
feedback submission failure. MIDI and control checks test forwarding decisions
only. The clock is ideal and feedback is polled but not used to steer it.
Only the model supplies per-transfer tags. The observed stock completion
callbacks take a device and endpoint number, without a submission token.
Do not substitute the active token on a potentially stale completion.
Require proof that close cancels and drains hardware events before reuse,
or add a driver-level association at submission and interrupt dispatch.
The mock callback test cannot establish that guarantee.

A failed submission marks the whole board failed. The caller must stop both
streams and reinitialize. There is no automatic recovery from a peripheral
fault. Additional work includes EP0 responses, IRQ-safe queue ownership,
handling incomplete isochronous transfers, FIFO allocation at initialization,
a real-time DSP producer and consumer, and physical USB verification.
