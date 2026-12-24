# Circuit Tracks 1.2.1 build 4486 — offline layout
Start here. Older notes describe individual experiments. This package contains source and an offline layout check only. Do not send its contents to the instrument.

Run `sh verify_layout.sh /absolute/path/to/base.bin` with Python 3, Clang with ARM target and host sanitizers, and a decoded stock application. The script checks the stock hash and regenerates layout.json. No vendor firmware is included.

The stereo capture candidate extends the 94-byte MIDI configuration. It passes the 125-byte MIDI/storage configuration through unchanged because storage uses endpoint 2. The reconstructed fixture matched bytes at offset 0x63c8 in userx14/circuittracksreverseengineering commit d6aec9fc9d975d65f54ed5ca16c096227e6974ab, Firmware-Analysis/ram_dump_firmware_0x08037988.bin. This does not establish which configuration a particular device will use.

The offline ARM placement uses 6524 bytes and 39 relocations. DSP code uses 2671 extra words including replay of the displaced R1 load. The host simulation missed 4411 of 90000 blocks at 12 microseconds of added delay per operation. This is a model, not a measured timing margin.

Before generating an update, verify a 4140-byte ARM RAM reservation and DSP scratch ownership, validate DSP condition flags and timing, connect the live descriptor dispatcher and USB service callbacks, install and verify branches, and validate the update format and recovery path. Playback and multitrack are outside this candidate. The tests do not run the linked code on a Circuit Tracks.

## RAM audit and USB limitation
Run `python3 ram_check.py /absolute/path/to/base.bin [snapshot.bin]`. The optional RAM dump must begin at 0x20000000. With no dump the script uses three reference words from the public snapshot cited above. Exit 2 means insufficient space. Exit 0 only indicates a numerical fit. Run `python3 -B ram_test.py` for boundary tests.

The allocator at 0x0801d7d8 rounds up to four bytes, compares the new cursor with the limit, and executes BKPT on overflow. At 0x20002b40 the snapshot has start 0x20006a58, limit 0x20044e58 and cursor 0x20044d68. This leaves 240 bytes. The region beyond the limit up to the initial stack pointer 0x20050000 has no verified ownership or stack high-water bound. Do not place state there on the basis of this snapshot.

The prototype USB descriptor still advertises playback and feedback. Only capture has a candidate DSP data path. Remove unsupported interfaces and corresponding control routes before a capture-only release, or implement the return path.
