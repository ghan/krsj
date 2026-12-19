#!/bin/bash
set -euo pipefail
overlay="$(cd "$(dirname "$0")/.." && pwd)"
app="${1:?Usage: package-dmg.sh /path/to/Station Desk.app /output/folder}"
output="${2:?Output folder required}"
mkdir -p "$output"
output="$(cd "$output" && pwd)"
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
codesign --verify --deep --strict "$app"
# Some lipo versions parse a second architecture as a second input file.
for arch in arm64 x86_64; do
  lipo "$app/Contents/MacOS/Station Desk" -verify_arch "$arch"
done
ditto "$app" "$stage/Station Desk.app"
ln -s /Applications "$stage/Applications"
cp "$overlay/LICENSE" "$stage/LICENSE.txt"
cat > "$stage/Install.txt" <<'INSTALL'
Station Desk 0.2.5 — Radio Saint Johns

Updating an existing installation
Quit Station Desk, drag Station Desk.app to Applications and choose Replace.
Reopen the app, check your output routing, then click Start rotation.
Your settings and queue are kept. Playback is paused on launch.

First installation
Drag Station Desk.app to Applications, then open it.
Choose Music folder in FOLDER ROTATION; the next hour fills automatically.
Choose your audio device and output pairs, then press Start rotation.

The app supports Apple silicon and Intel Macs running macOS 11 or newer.
This community development build is ad hoc signed, not Apple notarized.
macOS may require Privacy & Security > Open Anyway after the first launch.

Source, release notes, and configuration:
https://github.com/ghan/krsj
INSTALL
dmg="$output/Station-Desk-0.2.5-universal.dmg"
# hdiutil intermittently reports "Resource busy" on hosted build machines, so retry.
for attempt in 1 2 3 4 5; do
  if hdiutil create -volname "Station Desk" -srcfolder "$stage" -ov -format UDZO "$dmg"; then break; fi
  if [ "$attempt" = 5 ]; then echo "error: hdiutil could not create the disk image after 5 attempts" >&2; exit 1; fi
  echo "hdiutil create failed (attempt $attempt); retrying" >&2
  sleep $((attempt * 5))
done
hdiutil verify "$dmg"
(cd "$output" && shasum -a 256 "$(basename "$dmg")" > "$(basename "$dmg").sha256")
printf '\nInstaller: %s\n' "$dmg"
