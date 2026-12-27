#!/bin/sh
# Records the program's marks and its context switches. Run as root.
# [trace]
cd /sys/kernel/tracing || exit 1
echo sched:sched_switch > set_event
# The new shell names its own PID as the one to trace, then becomes marker.
sh -c 'echo $$ > set_event_pid; echo > trace; exec "$0"' "$OLDPWD/$1"
grep -E 'tracing_mark|=marker' trace |
    sed -E 's/^.{33}[^ ]* +//; s/ (prev|next)_(pid|prio)=[0-9]+//g'
echo > set_event
echo > set_event_pid
# [/trace]
