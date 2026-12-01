# CALL_Vars14Ai

**CALL-VARS — the black fox AI assistant.**

A young man with black fox ears, amber eyes, and a black jacket with an
amber fox emblem. He talks, does math, keeps a mailbox, and lives in a
VR fox den.

## Try it live

No install needed — try the demo in your browser:
[CALL-VARS Dev](https://muse.ai/s/call-vars-dev-gh6p4xuky6xay/v9amAnKLOFN9rgPQPpSfRiiG8gpzfEHN8HXidRQzfS4).
Nothing you enter is sent anywhere or saved on a server; your name and
facts stay in your own browser only, and the inbox and den reset on
reload.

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
character info, shutdown — plus the 3D-7D spatial engine (view, move,
rotate, set dimensions 3-7) and the voice toggle.

### The fox, upgraded to the character bar

The fox in the C++ program now talks, listens, sees (through the Qt
desktop app's camera), remembers, knows Saul's world, and acts:

- **Remembers you** — say "my name is Saul" or "remember that ..." and
  the fox keeps it in `call_vars_memory.txt` beside the inbox, across
  runs. Ask "what is my name" or "what do you know about me" any time.
- **Live news and weather** — ask "what are the top news stories of
  today" (Google News, top 6 with outlet) or "what is the weather"
  (Open-Meteo, Flint, Michigan by default; "weather in Detroit" or
  "weather in Paris tomorrow" work too). Both are keyless and fetched
  live; if a feed does not answer, the fox says so plainly — headlines
  and forecasts are never invented. Needs `curl`, which ships with
  Windows 10+ and is on the Linux CI runners.
- **Knows the ecosystem** — ask "tell me about FoxMail", "what is the
  three-leg hub", "what is OmniWeaver", or "what are your projects" and
  the fox answers from its bundled knowledge of Saul's projects.
- **Has views** — ask "what do you think about AI" or "do you agree"
  and the fox gives an honest opinion, including where it disagrees.
  Agreement is earned, never automatic. It never guesses: outside its
  reach it says so and offers the concrete work it can do.
- **Speaks out loud (Windows)** — menu option 10 toggles Windows
  speech (built-in SAPI through PowerShell), off by default. On Linux
  and macOS the fox talks in text only.

Run the checks with `sh scripts/call-vars-check.sh` — it compiles with
the same flags as the workflow and runs six smoke tests (startup, Fox
Math, 3D-7D, memory, ecosystem/opinions, live news/weather).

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
