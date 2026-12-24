#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if (( EUID == 0 )); then echo "Run bash install.sh as your regular Ubuntu user, without sudo."; exit 1; fi
exec > >(tee "$HOME/Relay-install.log") 2>&1
trap 'echo "Installation stopped at line $LINENO. See ~/Relay-install.log for details."' ERR
grep PRETTY_NAME /etc/os-release || true
echo "1/3 Checking the compiler, Qt and curl"
if ! (command -v g++ && command -v make && command -v python3 && command -v pkg-config && pkg-config --exists 'Qt5Widgets >= 5.12' libcurl && test -r /etc/ssl/certs/ca-certificates.crt); then
  sudo apt-get update
  sudo apt-get install --no-remove build-essential pkg-config qtbase5-dev libcurl4-openssl-dev ca-certificates python3
fi
pkg-config --print-errors --exists 'Qt5Widgets >= 5.12' libcurl
echo "2/3 Building Relay. This may take a few minutes."
make -B all
build/download-manager --cache | grep '^3,LRU,14$'
echo "3/3 Installing Relay for this account"
name=relay-download-manager
dir="$HOME/.local/opt/relay-2.1"
apps="$HOME/.local/share/applications"
install -Dm755 build/download-manager "$dir/bin/$name.new"
mv -f "$dir/bin/$name.new" "$dir/bin/$name"
for f in tests/server.py graphs/queue.png report/Relay-Engineering-Report.pdf; do
  install -Dm644 "$f" "$dir/share/$name/$f"
done
install -Dm644 "packaging/$name.png" "$dir/packaging/$name.png"
install -Dm644 "packaging/$name.png" "$HOME/.local/share/icons/hicolor/256x256/apps/$name.png"
mkdir -p "$apps"
python3 - "$dir" "$apps" <<'PY'
from pathlib import Path
import sys
d,apps=map(Path,sys.argv[1:])
name='relay-download-manager'
text=Path('packaging',name+'.desktop').read_text()
text=text.replace('/usr/bin/'+name,'"'+str(d/'bin'/name).replace('%','%%')+'"')
text=text.replace('Icon='+name,'Icon='+str(d/'packaging'/(name+'.png')))
(apps/(name+'.desktop')).write_text(text)
PY
if command -v update-desktop-database >/dev/null; then update-desktop-database "$apps" || true; fi
echo "Relay installed successfully. Open Show Applications and search for Relay Download Manager."
