# Optional VP9 and AV1 decoding

Experimental on Xe-LP with the TGL drivers. Target pairing for testing is
Tahoe with Graphics 0.4.6. Hardware decoding, simultaneous playback and
wake have not been qualified on this fork. No extra kext is required.
The standard kext package does not install or modify any user-space files.

## Build

Use the matching WhateverXe build and the **Video-decoders** CI artifact,
or build on Intel macOS with Xcode command line tools from the repository root.

```sh
git submodule update --init -- codecs/XeVP9 codecs/XeAV1
bash tools/build-codecs.sh
cd build/codecs
```

The following commands run from that directory or the extracted artifact.
Each installer modifies files under `/Library/GPUBundles` immediately.
Keep a separate bootable EFI and a complete copy of GPUBundles.
Use a signing identity trusted by your existing AMFI configuration.
Installation refuses an existing backup directory. After successful removal,
verify the original driver is restored and archive the matching backup
directory outside /Library before upgrading or reinstalling. Never discard
a backup to bypass this check. Signing and file replacement are not atomic.
Test one decoder at a time. Quit video apps before changing either driver.

## VP9

Install the VA extension, then add `-wex-g15-vp9` to OpenCore boot arguments
and reboot. This advertises VP9 to AppleGVA and allows the signed WebKit GPU
process to map V9. Leave this flag off without the matching VA extension.

```sh
sudo SIGN_IDENTITY="Your signing identity" bash XeVP9/install.sh install
bash XeVP9/install.sh status
```

Check for VP9 detours, V9 loaded by P or TGLVA and IOGVAXDecode set to 2.

## AV1

Install the Metal loader and VideoToolbox bundle. Add `-wex-av1` for WebKit GPU
access and reboot. The loader can register AV1 in other processes immediately
even without that argument. Omit XeAV1.kext to avoid a second sandbox hook.
The existing WhateverXe policy only extends executable mappings for the
verified Apple WebKit GPU process. Other sandboxed clients may still fail.

```sh
sudo SIGN_IDENTITY="Your signing identity" bash XeAV1/Tools/install.sh install
bash XeAV1/Tools/install.sh status
```

Check the loader and bundle status. In Chrome, compare the selected codec
(vp09 or av01) with the decoder in chrome://media-internals and hardware
support in chrome://gpu. Codec selection alone does not establish hardware
decoding. Check H.264, HEVC, Metal and sleep/wake after each change.

## Recovery

Remove the corresponding enable flag. For AV1, add `-xeav1off` to disable
registration on reboot. Flags alone do not restore patched files.
Run only the remove command for an installed decoder, before upgrading
Graphics. Use the matching original backups in /Library/XeAV1-backup and
/Library/XeVP9-backup. Reboot after removal. If signing or restoration fails,
restore the full saved GPUBundles copy or reinstall matching Graphics.

```sh
sudo SIGN_IDENTITY="Your signing identity" bash XeAV1/Tools/install.sh remove
sudo SIGN_IDENTITY="Your signing identity" bash XeVP9/install.sh remove
```

## Sources

[XeVP9](https://github.com/rodgod-rr/XeVP9) and
[XeAV1](https://github.com/AbyanDimas/XeAV1) are pinned submodules with
their own licenses. VP9 registration follows the
[g15-guc70 implementation](https://github.com/rodgod-rr/WhateverXe/tree/7254880b85880152f0d78b31d79a54422d190e0a).
