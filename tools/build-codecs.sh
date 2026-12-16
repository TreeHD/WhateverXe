#!/bin/bash
# Build separately from the kext. Never invoke an installer during the build.
set -euo pipefail
cd "$(dirname "$0")/.."
for name in XeVP9 XeAV1; do
    dir="codecs/$name"
    if [[ ! -f "$dir/LICENSE" || "$(git rev-parse "HEAD:$dir")" != "$(git -C "$dir" rev-parse HEAD)" ]]; then
        echo "Initialize pinned sources with git submodule update --init -- codecs" >&2
        exit 1
    fi
done
bash codecs/XeVP9/build.sh
make -C codecs/XeAV1 test bundle loader
out=build/codecs
mkdir -p "$out/XeVP9/build" "$out/XeVP9/tools" "$out/XeAV1/Tools"
cp codecs/XeVP9/build/V9 "$out/XeVP9/build/"
cp codecs/XeVP9/tools/*.py "$out/XeVP9/tools/"
cp codecs/XeVP9/LICENSE "$out/XeVP9/"
cp codecs/XeVP9/third_party/LICENSE* "$out/XeVP9/"
cp codecs/XeAV1/LICENSE codecs/XeAV1/build/XeAV1Ldr "$out/XeAV1/"
ditto codecs/XeAV1/build/XeAV1.bundle "$out/XeAV1/XeAV1.bundle"
cp codecs/XeAV1/Tools/mtl_dep.py "$out/XeAV1/Tools/"
cp docs/video-decoders.md "$out/"
# Keep tmp alive until the upstream EXIT trap runs under bash -u.
sed 's/^  local tmp target_name=/  local target_name=/' codecs/XeAV1/Tools/install.sh > "$out/XeAV1/Tools/install.sh"
# Require an explicit identity before touching a signed driver.
sed -e '2i\
set -e
' -e '/^    root;/i\
    : "${SIGN_IDENTITY:?Provide a trusted signing identity}"
' -e 's/|| echo "WARNING: signing $1 failed"/|| exit 1/' \
    -e '/^ *cp /s/ \&\& /; /g' codecs/XeVP9/install.sh > "$out/XeVP9/install.sh"
for installer in "$out/XeVP9/install.sh" "$out/XeAV1/Tools/install.sh"; do
    bash -n "$installer"
done
plutil -lint "$out/XeAV1/XeAV1.bundle/Contents/Info.plist"
for binary in "$out/XeVP9/build/V9" "$out/XeAV1/XeAV1Ldr" "$out/XeAV1/XeAV1.bundle/Contents/MacOS/XeAV1"; do
    lipo -verify_arch x86_64 "$binary"
done
git ls-tree HEAD -- codecs/XeVP9 codecs/XeAV1 > "$out/revisions.txt"
