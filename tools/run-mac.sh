#!/bin/bash
# Builds the timetable as a macOS app (mac/CMakeLists.txt) into build-mac/Timetable.app and runs it; the log goes to
# the terminal. Needs cmake from Homebrew. The app also runs on its own, from Finder, but then the log isn't shown.
#
# Usage: ./tools/run-mac.sh            (or the "Run on macOS" VS Code task)
set -euo pipefail
cd "$(dirname "$0")/.."

cmake -S mac -B build-mac -DCMAKE_BUILD_TYPE=Debug >/dev/null
cmake --build build-mac --parallel
exec ./build-mac/Timetable.app/Contents/MacOS/Timetable
