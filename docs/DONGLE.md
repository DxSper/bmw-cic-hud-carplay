# An MFi chip from a CarPlay dongle: is it an option?

CarPlay here needs an MFi identity as files (`MFI/`). Wireless CarPlay adapters contain a genuine Apple MFi chip.
[CatPlay](https://github.com/catplay-labs/catplay) is open firmware, in Rust, for some of them (Carlinkit Mini Ultra and relatives).
Read on 26 December 2026 from its source; nothing here has been tried.

| Way | Works today? | Why |
| --- | --- | --- |
| Plug the adapter into the CIC as if it were an iPhone | No | CatPlay asks the car to swap USB roles and become the device. The CIC stays the host, and our wired path expects Apple's usbmux and lockdown services, which CatPlay does not offer |
| Ask the adapter's chip to sign (CatPlay has an MFi server on the network) | Needs work on both sides | The adapter would have to appear as a USB network card. Here, a second `struct cp_mfi` beside `src/mfi/mfi_local.c` would ask it for the certificate and the signature. No key file in the car any more |
| Let the adapter do Wi-Fi, Bluetooth and MFi, and pass the streams on | Much work | Replaces the Realtek dongle too, but needs its own protocol between the two |

The second way is the one worth trying. Before that: CatPlay's repository has no licence, so its code cannot be copied here, only
its protocol spoken; and it does not make CarPlay faster, because the CIC's DSP still decodes every picture.
