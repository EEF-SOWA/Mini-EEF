#!/bin/sh
set -u

if [ "$#" -ne 3 ]; then
    echo "usage: tools/ui-golden.sh <baseline.png> <current.png> <diff.png>" >&2
    exit 2
fi

golden="${UI_GOLDEN_PY:-$HOME/dev/audio/knowledge/ui/golden_compare.py}"
mkdir -p "$(dirname "$3")" || exit 2
exec python3 "$golden" "$1" "$2" --max-delta=3 --max-percent=0 --diff="$3"
