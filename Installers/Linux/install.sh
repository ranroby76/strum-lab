#!/bin/bash
# Installs Strum Lab with its styles and sounds.
#   ./install.sh                 for you alone
#   sudo ./install.sh --system   for every user of this computer
#   add --remove to take it away again
# What you save in the plugin is in ~/.config/Fanan/Strum Live and is never touched.
set -e
cd "$(dirname "$0")"
system=no; remove=no
for x in "$@"; do
  case "$x" in
    --system) system=yes ;;
    --remove) remove=yes ;;
    *) echo "Unknown option: $x"; exit 2 ;;
  esac
done
if [ $system = yes ]; then
  vst3=/usr/lib/vst3; bin=/usr/local/bin; data="/usr/local/share/Fanan/Strum Lab"
else
  : "${HOME:?}"
  vst3="$HOME/.vst3"; bin="$HOME/.local/bin"; data="$HOME/.local/share/Fanan/Strum Lab"
fi
# An older version goes first, so that nothing of it is left.
rm -rf "$vst3/Strum Lab.vst3" "$data/Styles" "$data/Style sounds" "$data/Default sounds"
rm -f "$bin/strum-lab"
if [ $remove = yes ]; then rmdir "$data" 2>/dev/null || true; echo "Strum Lab is removed."; exit 0; fi
mkdir -p "$vst3" "$bin" "$data"
cp -R "Strum Lab.vst3" "$vst3/"
cp "Strum Lab" "$bin/strum-lab"; chmod +x "$bin/strum-lab"
cp -R Presets/. "$data/"
[ $system = no ] || chmod -R a+rX "$vst3/Strum Lab.vst3" "$bin/strum-lab" "$data"
echo "Strum Lab is installed. Restart your DAW."
echo "  Plugin  $vst3/Strum Lab.vst3"
echo "  App     $bin/strum-lab"
echo "  Styles  $data"
