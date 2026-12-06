#!/bin/sh

# Formats the sketch and every C/C++ source under src/ and mac/ with clang-format (style: .clang-format).
#
# Usage: ./tools/format.sh
cd "$(dirname "$0")/.." || exit 1
find timetable.ino src mac \( -name '*.ino' -o -name '*.cpp' -o -name '*.mm' -o -name '*.h' \) -print0 | xargs -0 clang-format --verbose -i
