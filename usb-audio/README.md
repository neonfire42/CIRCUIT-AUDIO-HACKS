# Circuit Audio Hacks · A36 build and installation

Record the **Novation Circuit Tracks** stereo mix over the same USB cable you use for MIDI. The A36 firmware adds a **48 kHz, 16-bit stereo input** called `Circuit Trk 36` to your recording software. It captures the full mix. Individual stems and audio playback from the computer are unsupported.

**1.0 development preview · A36**  
This is an unofficial, source-only project. You build the update locally from your own copy of Circuit Tracks firmware **1.2.1, build 4486**. Other Circuit models and firmware versions are unsupported.

> [!WARNING]
> Experimental firmware can prevent startup or cause data loss. Back up your projects, packs and samples, and have a stock recovery plan before flashing. Recovery from every failure has not been verified.

A36 uses A33’s scheduling and reads each 43-word DSP block in one routine. **Specify `--build A36`** in both commands below. The builder defaults to A33 for comparison.

## Offline build

Use a personal copy of the original Circuit Tracks 1.2.1 build 4486 SysEx. The builder checks the entire file against SHA-256 `bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd`. Other models and firmware versions are unsupported.

From the repository root, run `cd usb-audio` first. The development Mac used Python 3.15.3, Apple Clang 21 with ARM cross-compilation and host UBSan, and Node 26.15. No pip or npm packages are required.

```sh
python3 -B build_audio.py /path/to/stock.syx --build A36 --check-only
python3 -B build_audio.py /path/to/stock.syx --build A36
```

The first command runs checks in a temporary directory. The second writes a matched transfer page, SysEx file and build manifest under `dist/A36/`. Use A33, A34 or A35 in place of A36 for development. Move old output before rebuilding the same revision. Compiler changes can change the image. Check the reference hashes in [RELEASE.md](RELEASE.md) before hardware testing. Never upload generated firmware, local bundled installers, backups or device logs to this repository.

## Hardware testing

1. Connect only one Circuit Tracks directly over USB. Close other MIDI applications. Power off and hold Scales, Preset and Note while powering on.
2. Open the generated transfer HTML in Chrome on the Mac. Select its matching SysEx file, allow MIDI access and identify the bootloader. The template directory is for the builder only.
3. Start the experimental flash only if the model and revision are correct. Press Play when requested. Maintain power and USB until the device reports success and reboots. Do not repeat an active transfer.
4. Verify the running marker after reboot. Click Identify Circuit Tracks if automatic verification times out. If the marker is absent, stop and save the log. For recovery, use the official Novation Components firmware update workflow if the device is recognized. Contact Novation support if recovery is unavailable.
5. Record stereo from Circuit Trk 36 (or the corresponding build number) at 48 kHz. Follow the test plan in RELEASE.md. If the reader comparison fails, save the log and stop recording. Capture remains disabled until reboot.

## A36 test results

On one Circuit Tracks and one Mac, the device reported about **51 minutes of audio capture** with no inserted silence after priming, discarded blocks, service errors or observed DSP ring overflows.

During roughly five minutes of sequencer playback at 120 BPM, the MIDI clock averaged **120.02 BPM**. It stayed within 1 BPM of target in **288 of 294** two-beat windows. The six exceptions were the first window of each run.

These measurements describe MIDI arrival timing and firmware counters. Recorded beat spacing, repeated macro sweeps and stock recovery still need testing.

[Review the full test plan and reference hashes](RELEASE.md)

## Source map

- `work/a16/` contains the ARM runtime, DSP packing code, USB queue and linking tools.
- `work/a17/` contains the build entry point, scheduling policy, tests, installer generator and clock monitor. The directory names reflect development history.
- `work/observe/` and `work/live/clock/` provide diagnostic assembly and an independent SysEx encoder.
- `template/` supplies the base installer page. The builder replaces its version and file checks.

Credit to Ghillermo and Circuit Hacks for the firmware tooling. The vendored ct_fw.py retains its [MIT notice](work/a17/ch_tools/LICENSE). This project is independent of Novation. No stock image is included.
