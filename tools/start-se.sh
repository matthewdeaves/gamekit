#!/bin/sh
# Runs a program on a lone emulated Mac, a Mac SE (4 MB, System 6, no network) if not
# told otherwise, as a script says: it plays a minute, or a bench. Fails when the script
# does, when a report was asked for and is not there, or when the program read or wrote a
# word at an odd address: the emulated 68000 goes on, a real one stops with a bomb.
# After PeerChess tools/start-se.sh and Tiny Thunder tools/se.sh.
#
#   MACS=folder tools/start-se.sh PROGRAM.bin SCRIPT.dbg OUT [REPORT]
#
# MACS     has MODEL.ROM and a system disk: Apple's, so they are not here
# OUT      gets the script's pictures (it says /out/name.png), said, and `report`,
#          the text file the program wrote under the name REPORT
# MODEL    MacSE, or another that maxivmac knows. A MacII has 8 MB and 640 x 480 in 256
#          colours, and may read at odd addresses
# SYSTEM   the system disk in MACS: se.hfs, for a MacII ii.hfs
# MAC_IMAGE a container with hfsutils and, unless EMULATOR is given, a maxivmac that
#          knows --report-odd-access: the default is ours and not public
# SPEED    0: the speed of a real one (the default)
# EMULATOR another maxivmac; with FAST=1 one that need not wait for the clock
# FREE     so many bytes are left on the program's disk
# SAMPLES  how often to look where the program is, every 100 ms (EVERY), at the
#          line `samples` of the script: then ask tools/seprof
# The disk is called Game and the program Program: on the SE a double click at 471 105
# opens the disk, one at 109 108 the program.
set -eu
[ $# -ge 3 ] || { sed -n '8,27s/^# \{0,1\}//p' "$0" >&2; exit 2; }
macs=$(cd "${MACS:?a folder with MacSE.ROM and se.hfs}" && pwd)
model=${MODEL:-MacSE}
case $model in
MacII*) system=${SYSTEM:-ii.hfs} memory=8M screen=640x480x8 odd= ;;
*)      system=${SYSTEM:-se.hfs} memory=4M screen='' odd=--report-odd-access ;;    # only a 68000 minds
esac
for file in "$model.ROM" "$system"; do
    [ -f "$macs/$file" ] || { echo "$0: no $file in $macs" >&2; exit 2; }
done
mkdir -p "$3"
out=$(cd "$3" && pwd)
cp "$1" "$out/program.bin"
# a whole number of ms would beat with the 60 Hz of the Mac's tick
awk -v n="${SAMPLES:-0}" -v every="${EVERY:-100}" '
    $1 != "samples" { print; next }
    { for (i = 0; i < n; i++)
        printf "wait for %.0f\ninfo reg\nx/12w pc\nx/128w a7\n", every * 501350.4 + 7919 }
' "$2" >"$out/script.dbg"
if docker run --rm --network none --cpu-shares 64 --cpus 1 --memory 1g \
    --user "$(id -u):$(id -g)" -e HOME=/tmp ${FAST:+-e MAXIVMAC_UNTHROTTLED=1} \
    -v "$macs:/macs:ro" ${EMULATOR:+-v "$EMULATOR:/usr/local/bin/maxivmac:ro"} \
    -v "$out:/out" -w /out --entrypoint sh "${MAC_IMAGE:-council-mac-vms:odd}" -euc '
        cp "/macs/$5" /tmp/system.hfs
        truncate -s 8M /tmp/program.hfs
        hformat -l Game /tmp/program.hfs >/dev/null
        hmount /tmp/program.hfs >/dev/null
        hcopy -m program.bin ":Program"
        if [ -n "$2" ]; then
            free=$(hmount /tmp/program.hfs | sed -n "s/^Volume has \([0-9]*\) bytes free.*/\1/p")
            head -c $((free - $2)) /dev/zero >/tmp/filler
            hcopy -r /tmp/filler ":Zero"
        fi
        humount
        maxivmac --headless --silent --model="$4" --rom="/macs/$4.ROM" --ram="$6" \
            ${7:+--screen="$7"} --speed="$1" --eth=none $8 --dbg-script=script.dbg \
            /tmp/system.hfs /tmp/program.hfs >said 2>&1
        [ -n "$3" ] || exit 0
        hmount /tmp/program.hfs >/dev/null
        hcopy -t ":$3" /tmp/report
        humount
        tr "\r" "\n" </tmp/report >report' \
    sh "${SPEED:-0}" "${FREE:-}" "${4:-}" "$model" "$system" "$memory" "$screen" "$odd"; then
    :
else
    tail -12 "$out/said"
    echo "on a $model: FAILED, see $out"
    exit 1
fi
if [ -n "$odd" ]; then
    # The ROM makes one such access at the start: without it nobody has looked
    grep -aq "^odd access: " "$out/said" || { echo "the emulator does not report odd addresses" >&2; exit 2; }
    # Its own floppy driver reads its cell at $E19 now and then, whatever program runs
    if grep -a 'odd access: .*running application "Program"' "$out/said" |
        grep -v 'read at .00000E19, pc near .004347' >"$out/odd"; then
        head -3 "$out/odd"
        echo "on a $model: FAILED, a real one stops there, see $out/odd"
        exit 1
    fi
fi
echo "on a $model: ok"
