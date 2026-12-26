# CarPlay on the BMW head-up display (CIC)

[![Downloads](https://img.shields.io/github/downloads/DxSper/bmw-cic-hud-carplay/total?label=downloads)](https://github.com/DxSper/bmw-cic-hud-carplay/releases)
[![Release](https://img.shields.io/github/v/release/DxSper/bmw-cic-hud-carplay?include_prereleases&label=release)](https://github.com/DxSper/bmw-cic-hud-carplay/releases)
[![Views](https://hits.sh/github.com/DxSper/bmw-cic-hud-carplay.svg?label=views)](https://hits.sh/github.com/DxSper/bmw-cic-hud-carplay/)
[![Stars](https://img.shields.io/github/stars/DxSper/bmw-cic-hud-carplay)](https://github.com/DxSper/bmw-cic-hud-carplay/stargazers)
[![Issues](https://img.shields.io/github/issues/DxSper/bmw-cic-hud-carplay)](https://github.com/DxSper/bmw-cic-hud-carplay/issues)
[![Last commit](https://img.shields.io/github/last-commit/DxSper/bmw-cic-hud-carplay/hud-view)](https://github.com/DxSper/bmw-cic-hud-carplay/commits/hud-view)

An experiment: Apple CarPlay on the **factory windshield head-up display** of BMWs with the CIC head unit.

**[Download the prebuilt stick](https://github.com/DxSper/bmw-cic-hud-carplay/releases)** · [How it works](cpl/tools/hudview/README.md) · [Help wanted](cpl/tools/hudview/README.md#help-wanted) · [FAQ](FAQ.md)

![CarPlay's map as strokes on the windshield of an F30](cpl/tools/hudview/windscreen-carplay.jpg)

*The first strokes of CarPlay's map on a real F30 windshield, 25 December 2026.*

## Where it stands

| What | State |
| --- | --- |
| CarPlay strokes and icons on a real windshield (F30, CIC) | Seen, but small and hard to read |
| Whole pictures, 250 x 116 points, in colour | Leave BMW's own program correctly in an emulated CIC |
| Whole pictures on a real windshield | **Not tried yet: testers wanted** |
| Full-speed video | Not possible this way: a new picture takes seconds |

## Install the prebuilt stick

> [!WARNING]
> Test software, at your own risk. Use it parked, and only if you know how to restore your CIC. Whole pictures and this
> combination of fixes have not been tried in a car.

1. Download `bmw-cic-hud-carplay-*.zip` from the [releases](https://github.com/DxSper/bmw-cic-hud-carplay/releases). Nothing has to be compiled.
2. Unpack it to the root of a FAT32 USB stick.
3. Add your own MFi identity as `MFI/certificate.p7b` and `MFI/identity.pk8`. It is not included and cannot be given out here.
4. Check the [coding](#required-cic-coding) and that your [HmiMain version](cpl/README.md#supported-hmimain-builds) is supported.
5. Park, plug the stick into the CIC, and wait until the installer says it is done.
6. Set CarPlay to its dark appearance and start it, without guidance. The display runs through test cards marked "32" and "16",
   then CarPlay. Which number do you see? [Tell us](https://github.com/DxSper/bmw-cic-hud-carplay/issues), with a video if you can.
   Do not post the stick's `CPLOGS` folder: it can hold pictures of your CarPlay screen, with your location.

To switch it off, delete `CPLSET/hudview.on` from the stick and install again. To remove CarPlay, use `cic_cpl-recovery.zip` from the
same release.

## What it is based on

[FullBashes/bmw-cic-mmi](https://github.com/FullBashes/bmw-cic-mmi) 2027.1.43, **which is the one to take for normal use**, with fixes
from [wdijahah/bmw-cic-mmi](https://github.com/wdijahah/bmw-cic-mmi): #220, #224, #256, #294 and the still open #113, #238, #246, #277,
#295, #296, #297. Its Pre Release 3 is not in yet.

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
