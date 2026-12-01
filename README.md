# CALL_Vars14Ai

**CALL-VARS — the black fox AI assistant.**

A young man with black fox ears, amber eyes, and a black jacket with an
amber fox emblem. He talks, does math, keeps a mailbox, and lives in a
VR fox den.

## Try it live

No install needed — try the demo in your browser:
[CALL-VARS Dev](https://muse.ai/s/call-vars-dev-gh6p4xuky6xay/v9amAnKLOFN9rgPQPpSfRiiG8gpzfEHN8HXidRQzfS4).
Nothing you enter is saved; it resets on reload.

## What it does

- **Chat with memory** — CALL-VARS remembers your name and facts
- **Bidirectional audio** — speak through the microphone; he answers out
  loud in a deep, calm, fox-like voice, with a voice-replies toggle, a
  stop button, and Listen replay per reply
- **Fox Math** — StandardMath beside FoxMath in chat
- **FoxMail** — send, view, and delete messages, with AI Draft and Summarize
- **The Fox Den (VR)** — an animated 3D CALL-VARS on a glowing platform,
  with WebXR Enter VR and drag-to-look without a headset

## The C++ program

`call_vars.cpp` is the original C++ starting point: FoxCharacter,
FoxMathEngine (StandardMath vs FoxMath dual multiplication), and a FoxMail
inbox (`call_vars_inbox.txt`). Menu: talk, math, send message, view inbox,
character info, shutdown.

## The desktop app

`audiovisual/` holds the Qt 6 / C++17 desktop version: live voice via the
OpenAI Realtime API, camera still frames, text chat, and local FoxMath and
FoxMail. See [`docs/AUDIOVISUAL.md`](docs/AUDIOVISUAL.md). It builds on
Windows with Qt 6.8.3 and is checked daily by
`.github/workflows/call-vars-qt.yml`, which also publishes a downloadable
Windows build.

## Continuous integration

`.github/workflows/call-vars.yml` builds and tests the C++ program, and
`.github/workflows/call-vars-qt.yml` builds the Qt desktop app. Both run
daily at 06:00 UTC.
