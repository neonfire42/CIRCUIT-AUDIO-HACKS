# Circuit Tracks 4486 USB control prototype

Run `sh check.sh` with macOS Clang. With a decoded stock application in
this directory, run `python3 verify_map.py base.bin` then
`sh check.sh base.bin` to use both stock descriptor templates. The stock
application is not included. This release supersedes the integration notes
in the older README, IRQ and Shutdown documents. Compile ep0.c alone.
No firmware image, application patch, or hardware installer is included.

## Findings from the application image

The interface request call at 08037F9E reaches 0803AA80. At 0803AAAE it
calls the class setup slot. With zero wLength and a zero class result it
automatically invokes 0803B7D4, so manually sending another status there
would duplicate the reply. Data responses use 0803B7A8. The separate
40-byte mass storage configuration at 0805B3D8 uses bulk 82 and 02, also
used by our proposed audio profile. Never enable this adapter for storage.

## Required platform glue

Start with zeroed EP0 and bind_control. Implement quiet and cancel with
verified device routines. ep0_claim accepts only the proposed MIDI/audio
layout, after RX/EP0 sizing and before transfers. The platform must ensure
that descriptor is the active one and serialize configuration changes.
Call configure when configured. Invoke ep0_begin before every new setup,
including non-interface requests. ep0_class returns STOCK to chain to
the original class handler, CLASS_OK for a zero class result, and
CLASS_BUSY or CLASS_ERROR for nonzero. Never return these enum values
directly as stock class results. Poll ep0_poll without blocking the ISR.
Forward non-audio completions. Before switching profiles, force a verified
hardware reset, drain interrupts, call ep0_retire and discard the old state.
Retiring the software state alone cannot stop the peripheral.

The tests use mock endpoints and do not establish the runtime ABI, timing,
live descriptor selection, IRQ fencing, DSP streaming or macOS recognition.
