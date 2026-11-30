#!/usr/bin/env sh
# Writes the C++ of RetroFuturaGUI's predefined prefabs (source/Prefabs/<Name>/generated/) and of its own flavors and
# Aesthetics (source/Styling/generated/) from their .bechaml files with Roux, which checks the markup on the way. Run it
# after changing one of those .bechaml files, or after roux schema changed
# Schema.json. Roux is the folder ROUX names, else the one next to RetroFuturaGUI (../Roux), as in a project that has
# both as submodules. It is built first if it isn't yet
set -e
library="$(cd "$(dirname "$0")" && pwd)"
roux="${ROUX:-$library/../Roux}"

if [ ! -f "$roux/package.json" ]; then
    echo "Roux isn't at $roux. Set ROUX to its folder."
    exit 1
fi

if [ ! -f "$roux/cli/out/main.js" ]; then
    echo "Building Roux the first time..."
    (cd "$roux" && { [ -d node_modules ] || npm install; } && npm run build)
fi

node "$roux/cli/out/main.js" library "$library"
