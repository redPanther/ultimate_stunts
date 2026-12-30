#!/bin/bash
# Starts programs at the same time, each on a screen and with a home folder of its own, and expects that they still run
# after some seconds. For Linux without a screen; needs xvfb.
#
# usage: tools/smoketest.sh COMMAND...      each COMMAND can have options: "build/bin/ustunts --debug"

[ $# -gt 0 ] || { sed -n 2,5p "$0"; exit 1; }
folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT
export ALSOFT_DRIVERS=null

pids=()
for command in "$@"; do
	n=${#pids[@]}
	mkdir -p "$folder/$n/tmp"
	# An AppImage unpacks itself into TMPDIR. $command isn't quoted because of its options
	HOME="$folder/$n" TMPDIR="$folder/$n/tmp" xvfb-run -n $((90 + n)) -s "-screen 0 1024x768x24" \
		timeout -k 10 20 $command > "$folder/$n.log" 2>&1 &
	pids+=($!)
done

failed=0
for n in "${!pids[@]}"; do
	status=0
	wait "${pids[$n]}" || status=$?
	command="${*:n+1:1}"
	echo "--- $command"
	# 124: still running when the time was up, which is what we want
	if [ $status -eq 124 ]; then tail -n 5 "$folder/$n.log"
	else
		echo "::error::$command ended with status $status"
		cat "$folder/$n.log"
		failed=1
	fi
done
exit $failed
