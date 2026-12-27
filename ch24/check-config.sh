#!/bin/sh
# Verifies that the running kernel has the options an application needs.
# Usage: check-config.sh [config-file]; reads /proc/config.gz by default.
config=${1:-/proc/config.gz}
missing=0
case $config in
    *.gz) read_config() { zcat "$config"; } ;;
    *)    read_config() { cat "$config"; } ;;
esac

# [list]
for opt in CONFIG_POSIX_MQUEUE CONFIG_INOTIFY_USER CONFIG_EPOLL \
           CONFIG_TIMERFD CONFIG_SIGNALFD CONFIG_EVENTFD CONFIG_FUTEX \
           CONFIG_UNIX CONFIG_SHMEM CONFIG_CGROUPS CONFIG_SECCOMP_FILTER \
           CONFIG_PREEMPT_RT CONFIG_WATCHDOG CONFIG_FTRACE; do
    if value=$(read_config | grep "^$opt="); then
        echo "ok       $value"
    else
        echo "missing  $opt"
        missing=$((missing + 1))
    fi
done
# [/list]
echo "$missing option(s) missing"
[ "$missing" -eq 0 ]
