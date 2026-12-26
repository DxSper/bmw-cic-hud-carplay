# CarPlay for the BMW CIC, with the head-up display

[![Downloads](https://img.shields.io/github/downloads/DxSper/bmw-cic-hud-carplay/total?label=downloads)](https://github.com/DxSper/bmw-cic-hud-carplay/releases)
[![Release](https://img.shields.io/github/v/release/DxSper/bmw-cic-hud-carplay?include_prereleases&label=release)](https://github.com/DxSper/bmw-cic-hud-carplay/releases)
[![Views](https://hits.sh/github.com/DxSper/bmw-cic-hud-carplay.svg?label=views)](https://hits.sh/github.com/DxSper/bmw-cic-hud-carplay/)
[![Stars](https://img.shields.io/github/stars/DxSper/bmw-cic-hud-carplay)](https://github.com/DxSper/bmw-cic-hud-carplay/stargazers)
[![Issues](https://img.shields.io/github/issues/DxSper/bmw-cic-hud-carplay)](https://github.com/DxSper/bmw-cic-hud-carplay/issues)
[![Last commit](https://img.shields.io/github/last-commit/DxSper/bmw-cic-hud-carplay/lean)](https://github.com/DxSper/bmw-cic-hud-carplay/commits/lean)

[wdijahah/bmw-cic-mmi](https://github.com/wdijahah/bmw-cic-mmi)'s CarPlay with the open fixes already in, few options, and the phone's
turn arrows on the **factory windshield head-up display**.

**[Prebuilt sticks](https://github.com/DxSper/bmw-cic-hud-carplay/releases)** · [Head-up display](cpl/tools/hud/README.md) · [CarPlay](cpl/README.md) · [FAQ](FAQ.md)

![CarPlay's map as strokes on the windshield of an F30, with an earlier version](cpl/tools/hud/windscreen-carplay.jpg)

> [!WARNING]
> This version has not been in a car yet. It was tested on a PC and in an emulated CIC running BMW's own HmiMain, which has no DSP, no
> iPhone and no real head-up display. At your own risk, parked, and only if you know how to restore your CIC.

## Install

1. Take one zip from the [releases](https://github.com/DxSper/bmw-cic-hud-carplay/releases): `standard`, or `hud` for the head-up
   display. The programs are the same; `hud` has two more files in `CPLSET/`.
2. Unpack it to the root of a FAT32 stick and add your own MFi identity (`MFI/certificate.p7b`, `MFI/identity.pk8`). It cannot be
   given out here.
3. Check the [coding](#required-cic-coding) and your [HmiMain build](cpl/README.md#supported-hmimain-builds), park, plug the stick
   in and wait for the restart.

Change your mind: install the other zip over it. Remove everything: `cic_cpl-recovery.zip` on an empty stick. Both ways were run in
the emulated CIC, and the uninstaller left nothing behind.

## What is different from wdijahah's Pre Release 3

- The street name on the head-up display: its place and letter widths come from [Pedro98XX/bmw-cic-hud-carplay](https://github.com/Pedro98XX/bmw-cic-hud-carplay) (GPL-3.0).
- Fixes from open pull requests: #113, #166 (shorter), #228, #233, #239, #244, #246, #251, #263, #276, #277, #281, #295, #296, #297, #304. Thanks to their authors.
- The head-up display, in one module that does nothing without its two files.
- `tools/build.py` compiles on all processors.

Speed: the CIC's DSP decodes each 1280 x 480 picture in about 37 ms and is fully busy, which gives 19 to 25 pictures a second.
Better code on the main processor cannot change that; a smaller picture can. **Apple CarPlay > Settings > Picture** has
Sharp (as before), Balanced and Smooth (#299; its author measured 25.5 to 30.1 pictures a second in a car). They are in the
sticks from 0.3.0 on, whose DSP decoder is built with GCC instead of TI's compiler (#319). In the DSP simulator, decoding and
widening a picture takes about 17 % fewer cycles with Balanced and 40 % fewer with Smooth than decoding one of Sharp.

[An MFi chip from a CarPlay dongle instead of files?](docs/DONGLE.md)

## What is in this repository

Two plugins for the BMW CIC HIGH head unit, each installed by its own USB stick or both from one stick with an
on-screen menu, and the libraries they share.
Each plugin's README says how to build it.

> [!IMPORTANT]
> **Before opening an issue, read the [FAQ](FAQ.md).**

| Path                                  | What                                                    |
| ------------------------------------- | ------------------------------------------------------- |
| [`aa/`](aa/README.md)                 | AAPlugin: Android Auto                                  |
| [`cpl/`](cpl/README.md)               | CPPlugin: Apple CarPlay                                 |
| [`com/c64avc/`](com/c64avc/README.md) | H.264 High-profile decoder blob for the CIC's DM642 DSP |
| `com/wireless/realtek/`               | Realtek's RTL8821CU Wi-Fi and Bluetooth firmware        |
| [`com/instmenu/`](com/instmenu/README.md) | One stick for both plugins, chosen with the iDrive knob |

Clone with `--recurse-submodules` (or run `git submodule update --init --recursive` after a plain clone).

## Required CIC coding

Code the CIC (`CIC` / `HU_CIC`, e.g. with NCS Expert on E-series or E-Sys / BimmerCode on F-series):

| Parameter    | Value   | Why                                                                                                  |
| ------------ | ------- | ---------------------------------------------------------------------------------------------------- |
| `REMOTE_HMI` | `aktiv` | Required for HmiMain to load plugins (without it, installed plugins do not appear in Multimedia).    |
| `SVS`        | `aktiv` | Required for voice/call audio and microphone. [Troubleshoot CarPlay](cpl/README.md#troubleshooting). |

Leave `MIC_OVER_MOST` set to match your car's microphone wiring (`aktiv` if the microphone connects through Combox/TCU/ULF over MOST, `nicht_aktiv` if wired directly to the CIC).

Licences are per directory: `aa/LICENSE.md`, `cpl/LICENSE`, `com/c64avc/LICENSE`, `com/instmenu/LICENSE.md`,
`com/wireless/realtek/LICENCE.rtlwifi-firmware.txt`; `NOTICE` lists the third-party components.
