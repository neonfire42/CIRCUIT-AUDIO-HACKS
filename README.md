# Circuit Audio Hacks

Record the **Novation Circuit Tracks** stereo mix over the same USB cable you use for MIDI. The A36 firmware adds a **48 kHz, 16-bit stereo input** called `Circuit Trk 36` to your recording software. It captures the full mix. Individual stems and audio playback from the computer are unsupported.

**1.0 development preview · A36**  
This is an unofficial, source-only project. You build the update locally from your own copy of Circuit Tracks firmware **1.2.1, build 4486**. Other Circuit models and firmware versions are unsupported.

> [!WARNING]
> Experimental firmware can prevent startup or cause data loss. Back up your projects, packs and samples, and have a stock recovery plan before flashing. Recovery from every failure has not been verified.

## Get started

1. [Open the A36 build and installation guide](usb-audio/README.md). The audio project lives in the [usb-audio directory](usb-audio/).
2. Run the offline checks and build with `--build A36`. Omitting that option selects the older A33 reference.
3. Use the matching transfer page and SysEx file generated in `usb-audio/dist/A36/`. The inherited Circuit Hacks installers target other builds.
4. After the installer verifies A36, select `Circuit Trk 36` in your recording app and record in stereo at 48 kHz.

## A36 test results

On one Circuit Tracks and one Mac, the device reported about **51 minutes of audio capture** with no inserted silence after priming, discarded blocks, service errors or observed DSP ring overflows.

During roughly five minutes of sequencer playback at 120 BPM, the MIDI clock averaged **120.02 BPM**. It stayed within 1 BPM of target in **288 of 294** two-beat windows. The six exceptions were the first window of each run.

These measurements describe MIDI arrival timing and firmware counters. Recorded beat spacing, repeated macro sweeps and stock recovery still need testing.

[See measurements, build hashes and the 1.0 test plan](usb-audio/RELEASE.md)

## Credits

This fork builds on [Ghillermo’s Circuit Hacks](https://github.com/Ghillermo/CIRCUIT-HACKS-RC) and its contributors’ work. The [firmware tooling license](usb-audio/work/a17/ch_tools/LICENSE) is included. Circuit Audio Hacks is independent of Novation.
