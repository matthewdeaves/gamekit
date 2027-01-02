#!/bin/sh
# Code behind a processor's name that no compiler of ours has is in no program, and nobody
# is told: Retro68's for the Power Mac defines __ppc__, __PPC__ and __POWERPC__, and not
# __powerpc__, which others have too. Names every line that asks for one outside this list.
#   tools/cpu_names.sh FILE-OR-FOLDER...
set -eu
find "$@" -name '*.[chrS]' -exec awk '
    BEGIN {
        n = split("__ppc__ __PPC__ __POWERPC__ TARGET_CPU_PPC __mc68000__ __mc68020__ __m68k__" \
            " TARGET_CPU_68K __i386__ __x86_64__ __arm64__ __aarch64__", name, " ")
        while (n) ours[name[n--]] = 1
    }
    FNR == 1 { more = 0 }
    more || /^[ \t]*#[ \t]*(el)?if/ {
        words = split($0, word, /[^A-Za-z0-9_]+/)
        for (i = 1; i <= words; i++)
            if (word[i] ~ /^(_|TARGET_CPU_|m68k|mc68)/ && !(word[i] in ours) &&
                tolower(word[i]) ~ /ppc|powerpc|68k|68[0-9][0-9][0-9]|[ix][3-6]?86|arm|aarch/) {
                print FILENAME ":" FNR ": " word[i] " is no name that our compilers define"
                bad = 1
            }
        more = /\\$/
    }
    END { exit bad }' {} + >&2
