#!/bin/sh
# Builds the page people play GUP on in a browser: build/player/index.html (and its preview, card.jpg).
#   sh tools/build_player.sh       # needs git, node, and Pillow for the preview
# It is Jake Handy's FM-1 browser simulator (MIT, jakehandy/fm1-browser-simulator) at one commit, with
# web/player.patch on top and dist/gup.rfm1, the last release, inside. The gh-pages branch serves it.
set -e
cd "$(dirname "$0")/.."
SIM=2e921026bef9b661ad0b466a83af3a4f5110b051
D=build/player-src
rm -rf "$D" build/player
git clone -q https://github.com/jakehandy/fm1-browser-simulator "$D"
git -C "$D" checkout -q "$SIM"
git -C "$D" apply --whitespace=nowarn ../../web/player.patch
cp dist/gup.rfm1 "$D/firmware/gup.rfm1"
(cd "$D" && node tools/build.js)
mkdir -p build/player
cp "$D/dist/fm1-simulator.html" build/player/index.html
cp "$D/LICENSE" build/player/LICENSE-simulator.txt
touch build/player/.nojekyll
python3 -c "from PIL import Image; Image.open('docs/img/hub-card.webp').convert('RGB').save('build/player/card.jpg', quality=88)"
ls -l build/player
