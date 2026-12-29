# CLAUDE.md

AURA Keys: the free firmware (GPL-3.0-only) of Ledix Plugins for the M-Vave SMK-37 Pro, based on FMini-1 / Felucca. This repository
has everything of AURA Keys since 24 Dec 2026 (before that the source was `aura-synth-smk37/` in `ledixplugins/Synth`).

- `source/` the firmware, the editor (`web/editor_aura.html`), the installer (`web/instalar_aura.html`) and the tools. Its own
  `CLAUDE.md` and `DEVELOPING.md` are the older technical guides; where they differ, this file wins.
- `fmhub.json`, `README.md`, `RELEASE_NOTES.md`, `docs/card.png`: the card and texts on The Firmware Hub, which reads this repository
  and installs the **latest Release**. Keep one `.fwsc` there, `AURA-Keys-SMK37-Pro.fwsc`, and keep `sounds` and `verify`.
- `aura-synth-1.2/` the source of the old Release `v1.2`: do not touch.
- `.github/workflows/build.yml` builds and tests `source/` on a push to `main` and publishes; an identical build changes no file.
- `.github/workflows/audio-proof.yml` proves a change did not touch the sound: set `BASE` and push it, read the job's log.

## Rules

- The owner writes Portuguese (pt-BR): answer in Portuguese, simply. Code, comments and commits are English.
- The name: what the hub shows (`fmhub.json`, `docs/card.png`, `README.md`, `RELEASE_NOTES.md`, the video, and the virtual keyboard, the
  installer, the manual, the sounds and the cheat sheet opened with `?from=hub`) says **AURA Synth**; the site and the keyboard screen say AURA Keys (owner's decision, 28 Dec 2026).
- **The sound must never change**, nor be worse than FMini-1. Prove it before publishing.
- SMK-37 Pro only: no FM-1, SMK-37 Elite or MKE-P37 packages or mentions in public texts.
- Keep the version number (3.0.0; the Releases v2.6.8 and v2.6.9, the looks before it, stay as they were) unless the owner asks for another. Do not name FMini on the site, the editor or the installer;
  the credit stays in `CREDITS.md` and in the last section of `README.md` (the hub asks for a link to the original), never in
  `fmhub.json` nor at the top of a public text: what comes first is what AURA Keys does.
- The site (`ledixplugins/ledixplugins.github.io`, `firmware/aura-keys/`) has copies of the package, the editor, the installer
  (`tools/make_aura_installer.py`) and the emulator: update them together.
- The presets come from `source/tools/synth_library.json` (`python3 tools/gen_synth_presets.py`). AURA Synth uses the same presets and
  the same version: after a change here, update `ledixplugins/Synth` with its `tools/keys_para_synth.py`.
- Nothing is tested on a real keyboard unless the owner says so.
