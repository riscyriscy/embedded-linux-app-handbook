# Embedded Linux Application Handbook: companion code

Examples for The Embedded Linux Application Handbook by C. Paul Gordon.
Each `chNN/` directory holds the listings of that chapter, `gateway/` holds the
sensor gateway that runs through the book, and `captures/` holds the output
printed in the book. `ch28/` holds the Yocto recipe, the Buildroot external tree,
the RAUC files, the U-Boot slot script and the image health check, and `gateway/CMakeLists.txt` holds the
install rules that the recipe and the package use.

## Build

    make
    make CC=aarch64-linux-gnu-gcc BUILD=build-arm64

`ch08/json/json_frame.c` uses the cJSON library (`sudo apt install libcjson-dev`).
`make` does not build it. From the top of the repository:

    mkdir -p build/ch08
    gcc -std=gnu17 -Wall -Wextra -O2 -g -o build/ch08/json_frame \
        ch08/json/json_frame.c -lcjson

`ch19/logdemo` is built from two files, `logdemo.c` and `log.c`.
`ch08/bus_sdbus.c` needs the libsystemd development package and is skipped in
the cross build. The two warnings from `ch25/bugs.c` are deliberate errors.

## Notes

Some programs create objects in `/dev/shm`, `/dev/mqueue` and `/tmp`. The
tracing scripts in `ch27/` and the privilege examples need root. The hardware
examples in `ch16/` and `ch19/watchdog.c` need a board with the devices.
The exceptions are `ch16/serial.c`, which needs no board, `ch16/lines.c`, which
needs only the module from https://github.com/freemed/tty0tty, and `ch16/gpio.c`,
which `ch16/gpio_sim.sh` runs on the kernel's simulated chip (`gpio-sim`).
The Yocto and Buildroot files in `ch28/` need those build systems and have not
been built with them.
The tracing example in `ch19/marker-trace.sh` changes the kernel's Ftrace settings.
Opening the watchdog can reset the board. `ch14/suspend.c` suspends the machine
that it runs on.

The captures were made on a virtual machine with two CPUs running Linux 6.18,
except `captures/ch16/tnt.txt`, `pace.txt`, `gpio.txt` and
`captures/ch14/suspend.txt`, made on Linux 7.0 under QEMU.
None was made on a Raspberry Pi 5.
