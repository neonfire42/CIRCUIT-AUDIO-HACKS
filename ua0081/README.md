# UA0081 development recovery snapshot

UA0081 (phase59) is the current hardware-tested baseline. UA0079 exact source is missing; phase57 is a reconstruction. UA0080 (phase58) failed burst integrity; UA0081 matched, 198320 capture blocks, zero inserted silence, one observed ring overflow, roughly 101 BPM under load. Playback frames received: zero. Full duplex remains unverified. User reported slight choppiness and speed changes, best yet.

## Build
Supply official Novation 4486 SysEx locally. Run `python3 prepare_stock.py /path/to/official.syx`, then `python3 audit/phase59/build.py .` from this directory. Build uses existing ARM compiler tooling; the archived build scripts retain original temporary paths. This export has not been independently rebuilt. Original stock firmware, raw firmware images, personal packs, and stock disassembly are excluded. Installer patches and reverse-engineering source are included; review before public distribution. Existing repository license remains authoritative; preserve upstream notices.

UA0082 should target timing consistency without changing capture integrity or DMA ownership.
