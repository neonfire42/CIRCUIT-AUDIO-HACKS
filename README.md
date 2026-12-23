# Circuit Audio Hacks

Record your Novation Circuit Tracks stereo mix over USB at **48 kHz, 16-bit**. MIDI stays available on the same cable. Version **1.0.0-rc.2** supports recording the full mix only. Computer playback and individual stems are unsupported.

## Install in Chrome or Edge

[Open the installer on GitHub](https://github.com/neonfire42/CIRCUIT-AUDIO-HACKS/blob/main/Circuit-Tracks-USB-Audio.html), click **Download raw file** and open the saved HTML file. No terminal, compiler or source download is needed.

You’ll need your original Novation Circuit Tracks **1.2.1 build 4486** firmware file (.syx). The installer verifies the file, applies the patch locally and checks the result before enabling installation. No Novation firmware is supplied.

> [!WARNING]
> This unofficial update may prevent startup or cause data loss. Back up projects, packs and samples first. Have a stock recovery plan ready. Recovery is not guaranteed.

1. Download [circuittracks-firmware-4486.syx](https://components.novationmusic.com/api/v2/firmwares/168/file) from Novation and select it in the installer. The [full firmware list](https://components.novationmusic.com/api/v2/firmwares) uses the product name `circuit-tracks`.
2. Close MIDI apps and connect one Circuit Tracks directly by USB. With power off, hold **Scales + Preset + Note** while powering on.
3. Click **Identify Circuit Tracks**, allow MIDI access and click **Install**. Press Play when prompted. Leave USB and power connected through reboot.
4. Wait for verification. In your recording app, choose **Circuit Trk** and record in stereo at 48 kHz.

If verification times out, click Identify again after reboot. Save the log if verification still fails. Do not restart an active transfer. For stock recovery, use Novation Components if the device is recognized.

## Testing and credits

On one Mac and Circuit Tracks, the firmware reported about 51 minutes of capture with zero inserted silence after priming. Timing may vary with workload. The single-file installer has passed offline image comparison. Its hardware transfer still needs verification.

Thanks to Ghillermo and Circuit Hacks for the firmware tools. Independent of Novation. [Developer documentation](usb-audio/DEVELOPMENT.md)

## License

The original USB audio code, patches, installer and documentation by neonfire42 are available under the [MIT License](LICENSE). Ghillermo’s upstream notices are preserved. Novation firmware and third-party components retain their own terms.
