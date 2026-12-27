#!/bin/sh
# Records scheduler switches while a command runs, using tracefs directly.
# Usage: sched-trace.sh command [args]; the trace is written to sched.txt.
t=/sys/kernel/tracing

# [trace]
echo 0 > $t/tracing_on
echo > $t/trace                                 # empty the buffer
echo 1 > $t/events/sched/sched_switch/enable
echo 1 > $t/tracing_on
"$@"
echo 0 > $t/tracing_on
echo 0 > $t/events/sched/sched_switch/enable
cp $t/trace sched.txt
# [/trace]
