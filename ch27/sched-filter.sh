#!/bin/sh
# Reduces sched.txt to one short line per switch for the named threads.
grep -E 'comm=(low|medium|high) ' sched.txt |
sed -E 's/.* ([0-9.]+): .*prev_comm=([^ ]+).*prev_prio=([0-9]+)'\
'.*next_comm=([^ ]+).*next_prio=([0-9]+)/\1  \2(\3) -> \4(\5)/'
