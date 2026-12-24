# Build 4486 audio shutdown experiment

Start with drain.c and drain_test.c. Compile drain.c alone, which includes
the earlier prototype. Run sh check.sh with Clang. verify_map.py expects
the decoded application without its bootloader and checks 28 branches.

The stock close path 080246A8 → 0803893E → 080485B4 masks endpoint
interrupts and applies EC337800 / EFF37800 to IN / OUT control registers.
Both masks preserve bit 31. There is no observed wait for endpoint-disabled
completion in that routine. The flush path has a bounded wait, but the
wrapper at 080388B0 returns zero, so success alone cannot prove retirement.
Reference: ST RM0385, USB device endpoint disabling sequences.
https://www.st.com/resource/en/reference_manual/dm00124865-stm32f7-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf

Use gated_setup instead of audio_setup and direct_irq instead of tagged
callbacks in a serialized, synchronous integration. DEFER requires the EP0
owner to postpone status, call service_stop outside the IRQ and complete the
control request only on ACK. The 20 ms timeout is an experimental budget.
On timeout or failure discard the session and require a verified hardware
reset. Never clear failed as a recovery shortcut. A new setup arriving
during a deferred request needs EP0 cancellation logic from the platform.

The mock cancel and quiet functions are test doubles. A platform adapter
must arrange endpoint disable, retire pending hardware and software events,
and avoid disrupting MIDI on the shared receive path. hardware_busy is a
negative check only. A zero result is insufficient to assert quiet. If the
host stops polling and cancel is missing, the gate times out. If quiet is
missing, reuse is refused. The direct path assumes one completion per
submission and cannot distinguish a duplicate once the endpoint is reused.
No register-writing cancellation routine, USB control hook, image, or
device-side test is included. These checks do not establish hardware safety.
