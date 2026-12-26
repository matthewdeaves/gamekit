#!/bin/sh
# What tools/start-os9.sh runs in its container, with the names of the files that must be
# there afterwards. From Chess Barons tests/mac/os9.sh.
truncate -s 8M /tmp/program.hfs
hformat -l Zzgame /tmp/program.hfs >/dev/null
hmount /tmp/program.hfs >/dev/null
hcopy -m program.bin ":Program"
humount
# a network card without a network
sed 's/nic = f"tap,.*/nic = "user,id=n0"/' /opt/mac-vms/macvm.py >/tmp/macvm.py
python3 -I /tmp/macvm.py serve os9 --disk /tmp/program.hfs >said 2>&1 &

mac() { python3 -I /tmp/macvm.py ctl os9 "$@" >/dev/null; }
until [ -S /data/work/os9/ctl.sock ]; do
    kill -0 $! || exit 1
    sleep 2
done

# whether the system's disk has a file of that name, which may have two bytes a letter
has() {
    tr -d '\0' </data/work/os9/disk.qcow2 >/tmp/disk
    grep -qaF "$1" /tmp/disk
}
# picture NAME: a file with three bytes a dot, and its width and height
picture() {
    mac raw screendump "/tmp/$1.ppm"
    # shellcheck disable=SC2046     # P6, width, height
    set -- "$1" $(head -c 20 "/tmp/$1.ppm" | tr -c 'P0-9' ' ')
    wide=$3 high=$4
}
# shot NAME: for people; and to compare, without the menu bar, which has a clock, and
# without the strip at the bottom
shot() {
    mac shot "$1"
    cp "/data/work/os9/$1.png" .
    picture "$1"
    tail -c $((wide * (high - 24) * 3)) "/tmp/$1.ppm" | head -c $((wide * (high - 60) * 3)) >"/tmp/$1"
}
# open_it NAME BEFORE AFTER SECONDS: picks it in the front window and waits until it is open
open_it() {
    mac type "$1"
    sleep 5
    mac key cmd-o
    end=$(($(date +%s) + $4))
    while :; do
        sleep 5
        shot "$3"
        [ "$(cmp -l "/tmp/$2" "/tmp/$3" | wc -l)" -lt 20000 ] || return 0
        [ "$(date +%s)" -lt $end ] || { echo "$1 does not open"; exit 1; }
    done
}

# dot ROW: red, green and blue in the middle of a row of the desktop's picture
dot() { tail -c $((wide * (high - $1) * 3)) /tmp/desktop.ppm | tail -c +$((wide * 3 / 2 + 1)) |
    head -c 3 | od -An -tu1; }
# The desktop is blue below a light menu bar; the pictures of the start are not. Then
# come the icons.
desktop() {
    picture desktop
    # shellcheck disable=SC2046     # three numbers each
    set -- $(dot $((high - 60))) $(dot 3)
    [ "${3:-0}" -gt $((${1:-255} + 30)) ] && [ "${4:-0}" -gt 200 ] && [ "${6:-0}" -gt 200 ]
}
until desktop; do
    [ $((tries = ${tries:-0} + 1)) -lt 180 ] || { echo "no desktop"; exit 1; }
    sleep 10
done
shot desktop
tries=0 rest=0
while :; do                             # all icons; the one of our disk is the last
    sleep 60
    mv /tmp/desktop /tmp/before
    shot desktop
    if ! cmp -s /tmp/before /tmp/desktop; then rest=0; elif [ $((rest += 1)) = 2 ]; then break; fi
    [ $((tries += 1)) -lt 15 ] || { echo "the desktop does not come to rest"; exit 1; }
done
for file in "$@"; do
    if has "$file"; then echo "this disk had $file before"; exit 1; fi
done
mac click 560 400                       # the system has opened a window of its own
sleep 5
open_it zzga desktop folder 60
sleep 10
open_it prog folder open 120
while read -r what rest; do
    case $what in
    '' | '#'*) ;;
    wait) sleep "$rest" ;;
    shot) shot "$rest" ;;
    *)
        # shellcheck disable=SC2086     # its words are words
        mac "$what" $rest ;;
    esac
done <script
mac quit
sleep 3
# A picture shows that something happened, not that it was our program
for file in "$@"; do
    has "$file" || { echo "there is no $file: the program has not written it"; exit 1; }
done
