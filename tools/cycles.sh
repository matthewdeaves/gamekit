#!/bin/sh
# No routine grows slower by the way: a figure of tests/cycles.txt more than 1 % above
# its best in tests/cycles-best.txt needs a reason there, behind the best:
#   NAME: BEST, because ...
# A new best, a new name and one that is gone are written there too.
#   tools/cycles.sh [BEST NOW]
set -eu
cd "$(dirname "$0")/.."
awk '
    { name = $0; sub(/: [0-9].*/, "", name); n = substr($0, length(name) + 3) + 0 }
    NR == FNR { best[name] = n; why[name] = /, because ./; next }
    !(name in best) { print name ": no best is written down"; bad = 1; next }
    n < best[name] { print name ": " n " is a new best"; bad = 1 }
    n * 100 > best[name] * 101 && !why[name] { print name ": " n ", and was " best[name]; bad = 1 }
    { delete best[name] }
    END { for (name in best) { print name ": is measured no more"; bad = 1 } exit bad }
' "${1:-tests/cycles-best.txt}" "${2:-tests/cycles.txt}"
