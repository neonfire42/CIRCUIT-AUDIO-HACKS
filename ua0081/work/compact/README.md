# Circuit Tracks 1.2.1 build 4486 • stereo capture experiment

This archive contains source and offline test results only. No device writes or installable update. Run `sh check.sh /absolute/path/to/base.bin` with Python 3, Clang with ARM target and host sanitizers, and a decoded stock application. The final memory gate returns 2 when the reference heap cannot fit the state. For a separate full RAM snapshot based at 0x20000000 use `python3 ram_check.py /path/to/base.bin /path/to/snapshot.bin`. Size alone cannot establish ownership.

The 94-byte MIDI configuration becomes 193 bytes with four interfaces. The added audio function offers stereo PCM16 at 48 kHz from device to host on endpoint 0x82. The 125-byte storage configuration passes through unchanged. Playback and feedback are disabled. The queue holds 256 frames, primes at 128 and adjusts packets between 47 and 49 frames. Host tests use simulated callbacks and generated samples. They cannot establish timing on hardware.

The ARM candidate uses 1784 bytes of persistent state excluding stack and peripheral FIFOs. Public reference userx14/circuittracksreverseengineering commit d6aec9fc9d975d65f54ed5ca16c096227e6974ab, Firmware-Analysis/ram_dump_firmware_0x08037988.bin at offset 0x2b40, shows a cursor of 0x20044d68 and limit of 0x20044e58. The allocator at 0x0801d7d8 hits a breakpoint on overflow. Do not allocate this state there. No verified reservation exists above the heap.

Remaining work includes RAM and DSP scratch ownership, DSP condition flags, live USB and DSP callback integration, branch installation, hardware timing, recovery and update verification. No stock firmware included.

## Offline placement screen
The startup table at 0x0805b7b4 describes zero-fill starting at 0x20003d04 for 0x2d50 bytes and compressed initialized data. startup.py models the expansion routine at 0x080596c4. The recovered heap begins at 0x20006a58 and ends at 0x20044e58. The diagnostic at 0x0801d44a subtracts the allocation cursor from 0x2004fe00. This is an accounting boundary only. The scheduler at 0x0801d9cc reloads MSP through the vector table. The initial application vector specifies 0x20050000.

placement.py proposes [0x20044e60, 0x20045560) aligned to 32 bytes. This leaves 43168 bytes to the diagnostic boundary. No writes or absolute bindings are generated. Scanning every byte offset for literal addresses in that interval found no hits in the stock application, expanded startup data or the reference snapshot named above. The included placement.json covers the first two sources. To include an external reference dump run
`python3 -B placement.py /path/to/base.bin /path/to/snapshot.bin`.

Literal scans miss computed pointers and implicit memory use. A single snapshot cannot establish exclusive ownership. Check DMA destinations and stack high-water usage across startup, storage, project loading and playback before considering this range. The heap gate still exits 2 because the original allocator cannot supply the memory. This placement screen does not override it.

## Descriptor callback experiment
The stock class table at 0x0805a4bc uses the same getter at offsets 40, 44, 48 and 52. Its normal configuration dispatcher selects offset 44 when the speed byte is nonzero. The host model assumes that path is full speed and leaves the other three slots unchanged. Confirm the speed value on the device before integration. The caller writes byte 1 after return, so a writable buffer is necessary.

route_start requires a fresh zeroed state with controller callbacks bound, after stock configuration construction and before endpoint opens. This ordering is a requirement for the prototype and has not been verified on hardware. The adapter checks the 94-byte template except for the shared descriptor type (2 or 7). It returns the stock response for other configurations. Mode changes require a complete retirement and reset before re-enumeration. Fallback alone cannot retire active endpoints.

## Full-speed callback
The speed decoder at 0x08048514 maps masked values 2 and 6 to 3 and the other two to zero. The reset path at 0x08024562 converts nonzero to device byte 1. The public snapshot shows 3 at 0x20004d50 and 1 at 0x20005568. The configuration dispatcher selects offset 44 in that state. This evidence concerns a reference unit only.

getter_slot.h supplies full_speed_get with the stock one-argument signature. layout.py verifies the Thumb entry and zero binding in the ARM layout. The zero binding returns the stock descriptor. The simulated table binds host memory for active tests. No stock table was modified. No hardware execution or live memory reservation has occurred. The script exits 2 on the unresolved heap check.

## USB lifecycle adapters
The frame callback chains the stock class slot at offset 28 before checking deferred shutdown. The outer setup adapter cancels obsolete control replies. Suspend and resume adapters pause capture and preserve the remaining deadline using the stock millisecond getter. Host checks cover a five-second pause and a missing audio completion with continuing USB frames. No callbacks have been installed. A suspended bus supplies no frame deadline service. Pending hardware packets, disconnect and reset recovery still require validation. The 1784-byte state fits the proposed 1792-byte interval only on paper.

## Reconnect model
A pre-configuration reset retains the prepared descriptor buffer and clears advertisement. The class init adapter activates capture only after a new matching descriptor request and successful stock initialization. Session end or an active reset invalidates capture before stock dispatch. Reuse requires the DSP worker to reach PAUSED and a platform drain check at cold hardware initialization. reconnect_test.c simulates the drain check. The live driver has no verified drain implementation. A warm reset after streaming does not automatically re-enable capture.

## Offline DSP link
Run python3 -B integrate.py with the decoded application path. The tool stages eleven USB changes and the DSP program in memory. The stock loader at 0x08029200 consumes two header words and chunks of at most 170 words. The table at 0x08029700 stays intact. A wrapper at the main transfer call selects the staged program only for the primary program address on channel zero with valid state. The copied program calls the capture code at P:0x2a60 from P:0x274 and resumes at P:0x276. The alternate and companion entries are unchanged. No update file is written. This build does not establish DSP scratch ownership, condition-code safety, real-time performance, ARM startup binding or service scheduling. Do not install it.

## Startup and worker integration
The staged image includes a startup wrapper at 0x0805b968, after initialized data expansion and before all ten stock constructors. The candidate 1792-byte region includes 1784 bytes of state and two guard words. The initial heap cursor must equal the heap base. A 4 KiB minimum instantaneous MSP clearance is an engineering assumption, not a stack depth bound. These checks do not reserve memory against other users or DMA. The linked binding remains zero. With zero binding the transfer wrapper uses the original DSP program. The provisional four-byte boot latch at 0x20006a54 prevents stale guard words from enabling a failed startup. Its location between zero-fill and heap is screened for literal references only. Neither this location nor the capture region has proven exclusive ownership. No image is ready for installation.

The USB start adapter checks the reciprocal device/controller pointers before binding the worker. Its endpoint idle check assumes synchronous ISR delivery without software queues. The service wrapper chains the original pass inside the semaphore. Both DSP load call sites select whether the worker may run. Live scheduling, DMA and stack ownership, DSP scratch and status flags, and physical endpoint retirement remain unverified.


## Configuration ordering
The controller initialization at 0x080363aa precedes interface registration. The final configuration is assembled by the call at 0x0803646c. The staged adapter replaces the tail branch at 0x08036476 after assembly and calls stock start at 0x08037f26. The original FIFO setup is preserved. A confirmed MIDI-only descriptor allows resizing TX2 from 32 to 64 words before connection. The adapter leaves TX1 alone. Storage passthrough and MIDI-only sizing are host simulations. The timing of the DSP program relative to first enumeration remains unverified.
