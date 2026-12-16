"""Adapt the pinned installers in the artifact only. Never run them here."""
from pathlib import Path

src = Path("codecs")
out = Path("build/codecs")


def replace(text, old, new):
    if text.count(old) != 1:
        raise ValueError(f"Review changed upstream installer near {old!r}")
    return text.replace(old, new)


def notice(source, dest):
    text = (src / source).read_text()
    block = text[text.index("/*"):text.index("*/") + 2]
    assert "Intel Corporation" in block and "Permission is hereby granted" in block
    (out / dest).write_text(block + "\n")


notice("XeAV1/ThirdParty/Intel/mhw_vdbox_avp_hwcmd_g12_X.h", "XeAV1/LICENSE-intel")
notice("XeVP9/src/vp9prob.c", "XeVP9/LICENSE-prob")
notice("XeVP9/third_party/codec_def_vp9_probs.h", "XeVP9/LICENSE-tables")

identity = ': "${SIGN_IDENTITY:?Provide a trusted signing identity}"'
fresh = '''[ ! -e "$backup" ] && [ ! -L "$backup" ] || {
    echo "Existing $backup; verify restored Graphics and archive backups first" >&2
    exit 1
  }'''
av = (src / "XeAV1/Tools/install.sh").read_text()
# EXIT runs after the function returns, outside the scope of local tmp.
av = replace(av, 'local tmp target_name=', 'local target_name=')
av = replace(av, 'cmd_install() {\n  require_root', f'''cmd_install() {{
  require_root
  {identity}
  {fresh.replace("$backup", "$BACKUP_DIR")}''')
av = replace(av, 'cmd_remove() {\n  require_root', '''cmd_remove() {
  require_root
  ''' + identity + '''
  for host in AppleIntelTGLGraphicsMTLDriver CS; do
    if [ -f "$MTL_MACOS/$host" ] && [ ! -f "$BACKUP_DIR/$host" ]; then
      echo "Missing Metal backup for $host" >&2; exit 1
    fi
  done
  [ -f "$BACKUP_DIR/AppleIntelTGLGraphicsMTLDriver" ] || {
    echo "Missing Metal backup" >&2; exit 1
  }''')
(out / "XeAV1/Tools/install.sh").write_text(av)

vp = (src / "XeVP9/install.sh").read_text()
vp = replace(vp, '#!/bin/bash', '#!/bin/bash\nset -e')
vp = replace(vp, '|| echo "WARNING: signing $1 failed"', '|| exit 1')
vp = replace(vp, '    j=$(rd', '''    ''' + identity + '''
    ''' + fresh.replace("$backup", "$BK") + '''
    lipo "$BIN" -verify_arch x86_64
    codesign --verify "$BIN"
    [ "$(stat -f %z "$BIN")" -ge "$((0x7F3FF0 + 8))" ] || {
      echo "Truncated VA image" >&2; exit 1
    }
    j=$(rd''')
vp = replace(vp, '    root; rm -f "$M/V9" "$CONF" "$MODE"', '''    root
    ''' + identity + '''
    for host in TGLVA P; do
      if [ -f "$M/$host" ] && [ ! -f "$BK/$host" ]; then
        echo "Missing VA backup for $host" >&2; exit 1
      fi
    done
    [ -f "$BK/driver" ] && { [ -f "$BK/P" ] || [ -f "$BK/TGLVA" ]; } || {
      echo "Missing VA backup" >&2; exit 1
    }
    rm -f "$M/V9" "$CONF" "$MODE"''')
start = vp.index("    for f in driver:")
end = vp.index("    echo on", start)
vp = vp[:start] + '''    cp "$R/build/V9" "$T/V9"
    for f in V9 "$lib" driver; do chmod 755 "$T/$f"; sign "$T/$f"; done
    for f in V9:V9 $lib:$lib driver:AppleIntelTGLGraphicsVADriver; do
      s=${f%%:*}; d=$M/${f#*:}
      cp "$T/$s" "$d.new"; mv -f "$d.new" "$d"
    done
    sign "$B"
''' + vp[end:]
(out / "XeVP9/install.sh").write_text(vp)
