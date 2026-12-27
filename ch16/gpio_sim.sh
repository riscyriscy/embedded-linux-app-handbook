#!/bin/sh
# Makes a simulated 8-line GPIO chip and presses a bouncing button on line 1.
# Run as root:  sh ch16/gpio_sim.sh build/ch16/gpio [DEBOUNCE_MS]
set -e
prog=$1
ms=${2:-5}
cfg=/sys/kernel/config/gpio-sim/gateway
modprobe gpio-sim 2>/dev/null || true
mkdir -p $cfg/bank0
echo 8 > $cfg/bank0/num_lines
echo 1 > $cfg/live
chip=$(cat $cfg/bank0/chip_name)
pull=/sys/devices/platform/$(cat $cfg/dev_name)/$chip/sim_gpio1/pull

$prog /dev/$chip 0 1 $ms &
sleep 1
# One press with contact bounce: low, high, low, high, then low and held.
for level in down up down up down; do
    echo pull-$level > $pull
done
sleep 1
echo pull-up > $pull           # release
sleep 1
kill $!
wait $! 2>/dev/null || true

echo 0 > $cfg/live
rmdir $cfg/bank0 $cfg
