# bmw-cic-mmi: Android Auto and CarPlay for the BMW CIC head unit

> [!NOTE]
> **This fork is an experiment: CarPlay on the factory windshield head-up display.** Strokes of CarPlay's map were drawn
> on the windshield of an F30 (25 Dec 2026), small and still hard to read, in the arrow area only. [How it works, and how to help](cpl/tools/hudview/README.md).
> For normal use, take the original: [FullBashes/bmw-cic-mmi](https://github.com/FullBashes/bmw-cic-mmi).
>
> It starts from FullBashes' 2027.1.43 and adds fixes from [wdijahah/bmw-cic-mmi](https://github.com/wdijahah/bmw-cic-mmi):
> #220, #224, #256, #294 and the still open #113, #238, #246, #277, #295, #296, #297. Its Pre Release 3 is not in yet.
> This combination compiles, but has not been tried in a car.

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
