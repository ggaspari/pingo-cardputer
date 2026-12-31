# Pingo on the Cardputer

*[Leia em português](README.md)*

Type on the M5Stack Cardputer keyboard, press **enter**, and the ESP32-S3 itself speaks, in English or Brazilian Portuguese. No network, no SD card, no PSRAM. The voice is [Pingo edge](https://github.com/SemFence/pingo-ptbr-edge), by SemFence, using the same models as that project's `web/` folder.

A single firmware covers both the original Cardputer and the ADV: it detects the board at power-on.

**It starts in Portuguese.** Press `fn` + `L` to switch to English: the voice, the on-screen text and the help all change together, and the choice is saved.

<a href="docs/video/pingo-cardputer.mp4?raw=true"><img src="docs/video/pingo-cardputer.gif" width="432" alt="Cardputer mockup: a sentence is typed, then spoken"></a>

**[Download the video with sound](docs/video/pingo-cardputer.mp4?raw=true)** (mp4, 33 s). This is a mockup: the screen comes from the firmware code and the voice from the same engine running on a PC. Typing is sped up.

| Typing | Speaking, male voice, 1.2x |
|---|---|
| ![English sentence on screen, with the cursor](docs/telas/ingles-digitando.png) | ![Greyed-out sentence and the progress bar](docs/telas/ingles.png) |
| **Help (`fn` + `H`)** | **In Portuguese, with `~` waiting for its letter** |
| ![List of keys, in English](docs/telas/ingles-ajuda.png) | ![Portuguese text on screen with the tilde highlighted](docs/telas/digitando.png) |

These screens are rendered by the firmware's own drawing code (`tools/gera_telas.sh`); they are not photos.

## Installing

The file is [`dist/pingo-cardputer.bin`](dist/pingo-cardputer.bin). Save it to your computer with GitHub's download button. The same file works for every method below.

### With M5Launcher, from a computer

[M5Launcher](https://github.com/bmorcelli/Launcher) lives on the Cardputer and holds several programs; Pingo becomes one more. These steps were checked against the code of Launcher 3.1/3.2.

**1. Install M5Launcher** (skip this if you already have it). This erases whatever is on the Cardputer.

1. Turn the Cardputer off, hold **G0**, plug the USB cable into the computer, then release.
2. In Chrome or Edge, open the [Launcher Flasher](https://bmorcelli.github.io/Launcher/), pick **M5Stack Cardputer** (also the right choice for the ADV) and install over the USB port.
3. Turn it off and on again.

**2. Send Pingo from the browser, no SD card needed**

1. Turn the Cardputer on and press **enter** on the Launcher start screen to open the menu. The arrows are `;` `.` `,` `/`, and `` ` `` goes back.
2. Open **WUI** and choose the network:
   - **my Network**: the Cardputer joins your Wi-Fi, the same one your computer is on;
   - **AP mode**: it creates a network called `Launcher`; connect your computer to it.
3. On the computer, open the IP address shown on the Cardputer screen in a browser, with `http://` in front.
4. Log in with user `admin` and password `launcher`, unless you changed them.
5. Click **OTA**, choose `pingo-cardputer.bin`, wait for the file to be analyzed and confirm the installation.
6. When the page shows `Instalation Complete, Restart your device!`, turn the Cardputer off and on.

**Or from an SD card** (FAT32, preferably up to 32 GB)

1. On the computer, copy `pingo-cardputer.bin` to the card, then put the card in the Cardputer.
2. In Launcher, open **SD**, choose the file, then **Install**.

**3. Opening and switching programs**

- At power-on, just wait: Launcher opens the installed program. If there are several, press its number on the start screen.
- To get back to Launcher, turn the Cardputer off and on, then press **enter** on the start screen.
- If you run out of space, delete an old program from the Launcher menu. Pingo takes 1.2 MB.
- To update, repeat step 2 with the new file, keeping the same name.

### Straight over USB, without Launcher

This erases whatever is on the Cardputer, Launcher included.

1. Turn the Cardputer off, hold **G0**, plug in the USB cable, then release.
2. Run `esptool.py --chip esp32s3 write_flash 0x0 dist/pingo-cardputer.bin`, or use the browser (Chrome/Edge) at <https://espressif.github.io/esptool-js/> with address `0x0`.
3. Turn it off and on again.

## Keys

| Key | What it does |
|---|---|
| `enter`, or the G0 button | speaks; while speaking, starts over |
| `fn` + `` ` `` (esc) | stops speaking; when idle, clears everything |
| `tab` | female / male voice |
| `fn` + `L` | Portuguese / English, for the voice and the screen |
| `fn` + `-` `=` | volume, 0 to 10 |
| `fn` + `[` `]` | speed, 0.5x to 2.0x |
| `fn` + `;` `.` | previously spoken sentences (the last 8, until power-off) |
| `fn` + `,` `/` | moves the cursor |
| `fn` + backspace | deletes a word |
| `fn` + `H` | on-screen help |

Once spoken, a sentence turns grey: the next letter you type starts a new one. Voice, language, speed and volume are saved.

Numbers, times, dates, currency and % are read out in words. Each text can have up to 240 characters.

### Accents, for Portuguese

The Portuguese model reads straight from the letters: "esta" and "está" sound different, so accents are worth typing. There are two ways:

- **Before the letter**, as on a US-International keyboard: `'` `a` = á, `~` `a` = ã, `^` `e` = ê, `` ` `` `a` = à, `'` `c` = ç. The mark followed by a space (or typed twice) comes out on its own. This only applies in Portuguese; in English, `'` is a plain apostrophe.
- **After the letter**, with `alt`: a → á → ã → â → à, c → ç, u → ú → ü.

## How it works

| Where | What |
|---|---|
| core 1 | text reading and vocoder |
| core 0 | decoder (the engine's own task), keyboard, screen and speaker |
| `main/app.c`, `teclas.c`, `tela.c` | editor, keyboard and screen, in portable C |
| `main/hal_cardputer.cpp` | the board: M5Unified, the original's key matrix and the ADV's TCA8418 |
| `components/` | both languages in one firmware (from Pingo's installer) |
| `third_party/pingo/` | the original engine and weights, unmodified; `tools/atualiza_pingo.sh` refreshes them |

After each sentence, the USB port prints a `FALA` line. Its fields are `velocidade`, the speed (`2.00x` = twice real time); `primeiro`, the time to first sound; `ram`, the free RAM; and `falhas`, how many times the audio ran out of data. It should say `falhas=0`.

## Building and testing

You need ESP-IDF 5.5 in `~/esp/esp-idf` or in `IDF_PATH`.

```bash
tools/compila.sh                # builds dist/pingo-cardputer.bin
tests/roda.sh                   # editor, accents, keyboard and screens, on the computer
tools/gera_telas.sh             # redraws the screens in this README
tools/compila.sh emu && . ~/esp/esp-idf/export.sh && python tools/testa_qemu.py
```

The last one runs the program on an emulated ESP32-S3 with scripted key presses and compares the audio with the desktop engine's.

Version 1.0.1 was tested and works on an original Cardputer. Version 1.1.0, which adds the English interface, has only been through the desktop tests and the emulator. Not yet tested on the ADV.

## License

**Non-commercial use only.** Pingo edge belongs to SemFence (Gustavo Toledo): code under [PolyForm Noncommercial 1.0.0](third_party/pingo/LICENSE-CODE.md), weights under [CC BY-NC 4.0](third_party/pingo/LICENSES/CC-BY-NC-4.0.txt). This firmware contains both, so the same terms apply; commercial use requires permission from [SemFence](https://semfence.com).

Required Notice: Copyright 2026 SemFence (https://semfence.com)

It also uses ESP-IDF (Apache-2.0), M5Unified and M5GFX (MIT; M5GFX includes parts under their own licenses), the key map from the M5Cardputer library (MIT) and the [DejaVu Sans Mono](third_party/pingo/LICENSES/DejaVu-Sans-Mono.txt) font.
