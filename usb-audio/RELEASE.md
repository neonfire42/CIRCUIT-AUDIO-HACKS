# 1.0 release preparation

Draft only. No stable tag or public firmware distribution is planned until timing and recovery have been evaluated. The browser installer applies a local patch to user-supplied firmware.

## Timing evidence

One Circuit Tracks and one Mac, 120 BPM target. Each reading spans 48 MIDI clock intervals while transport is running. The average is total beats divided by elapsed time. Runs differ in length and knob activity. These are host arrival measurements, not direct audio onset measurements.

| Build | Playback windows within 1 BPM | Mean BPM | Range in BPM | Mean DSP read | Longest service gap |
| --- | --- | --- | --- | --- | --- |
| A33 | 101/122 | 120.03 | 110.53–125.48 | 304.0 µs | 16 ms |
| A34 | 21/44 | 118.26 | 105.34–121.59 | 313.6 µs | 15 ms |
| A35 | 50/82 | 120.01 | 112.23–130.19 | 312.3 µs | 8 ms |
| A36 | 288/294 | 120.02 | 119.50–121.56 | 257.9 µs | 17 ms |

Keep A33 as the reference. Mean absolute deviations from 120 BPM were 0.78, 2.00 and 1.29 BPM for A33, A34 and A35 respectively. A35 reduced the deepest dip but showed a larger catch-up peak than A33. Its clock monitor restarted during playback. These figures cover complete windows only. They do not isolate the recording or knob movement intervals.

All four runs reported zero inserted silence after priming and no observed DSP ring overflow. A33, A34 and A36 reported zero service errors and discards. A35 reported two service errors and one discard. The first fault was a USB stream change during DSP work. The log does not establish when this occurred or whether it was audible. Test stream transitions separately from steady recording.

## A36 hardware result

A36 retains A33 scheduling. The ARM code reads each 43-word block in a single routine while preserving the three-byte command boundaries, status checks and timeout behavior. The host tests cover 1,075 injected faults. The unit verified A36 after reboot. Across six transport starts, only the first window of each run exceeded the 1 BPM tolerance. The remaining 288 windows ranged from 119.50 to 120.49 BPM. Mean absolute deviation across all windows was 0.36 BPM. Individual MIDI tick intervals ranged from 8.6 to 30.0 ms, so the window averages do not imply jitter-free audio.

The device reported 4,588,963 blocks of 32 stereo frames, equivalent to about 51 minutes of capture at 48 kHz. About five minutes of transport playback were measured. The log does not prove uninterrupted playback, physical knob activity or audible quality. Keep A36 as the leading candidate pending the tests below.

## Historical SysEx SHA-256 (numbered USB names)

- A33  9374adf1714bed1ae2f68d4518c99e934d5d501ce52396694ad820430470089a
- A34  2642de0eacd0a21f3addfea31c5340221ecc8fdcecd4e5dc52facd4aa3eca00f
- A35  dec1b4711fe8dfc2c6efe9c5a0c8c15129c721ee5d749655fcc54a780fdf96d3
- A36  861e1383f44f903a483d0924abbeb083b30df7fa51884651dff0e16c408f1dd8

## Current installer

The A36 build with USB name `Circuit Trk` has SysEx SHA-256 `6fd4b321082989035d6f4edcc16c05d62a9ff38406316c0f8a2ccac9cf7435c5`. The USB product name and firmware identifiers changed. The new name was confirmed on hardware using a private installer.

## Before tagging 1.0

- [ ] Repeat A33 and A36 with the same project, tempo and recording settings. Start recording first. Play for 10 seconds untouched, sweep the same macro for 10 seconds, then leave it alone for 10 seconds. Repeat three times. Read audio status and DSP timing while recording and save the transfer log privately.
- [ ] Compare the clock distribution and recorded beat spacing. Check for audible slowdown, catch-up, clicks, channel errors and dropouts. Resolve the timing issue before claiming stable timing.
- [ ] Test a long recording, transport restart, stream close and reopen, USB reconnect, power cycle, MIDI and project recall. Verify stock restoration on suitable hardware before recommending recovery.
- [ ] Confirm supported host/toolchain combinations, review attribution and choose license terms for original contributions. Keep the third-party notice.
- [ ] Rebuild from the exact candidate commit, verify checksums and inspect the source archive. Publish only after maintainer review.
