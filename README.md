# Embedded Linux Application Handbook: companion code

Examples for The Embedded Linux Application Handbook by C. Paul Gordon.
Each `chNN/` directory holds the listings of that chapter, `gateway/` holds the
sensor gateway that runs through the book, and `captures/` holds the output
printed in the book.

## Build

    make
    make CC=aarch64-linux-gnu-gcc BUILD=build-arm64

`ch08/bus_sdbus.c` needs the libsystemd development package and is skipped in
the cross build. The three warnings from `ch25/bugs.c` are deliberate errors.

## Notes

Some programs create objects in `/dev/shm`, `/dev/mqueue` and `/tmp`. The
tracing scripts in `ch27/` and the privilege examples need root. The hardware
examples in `ch16/` and `ch19/watchdog.c` need a board with the devices.
Opening the watchdog can reset the board.

The captures were made on a virtual machine with two CPUs running Linux 6.18.
None was made on a Raspberry Pi 5.
