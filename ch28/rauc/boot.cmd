# Choose a slot the way RAUC expects. BOOT_ORDER lists the slots in the
# order to try them; BOOT_A_LEFT and BOOT_B_LEFT count the tries left.
test -n "${BOOT_ORDER}" || setenv BOOT_ORDER "A B"
test -n "${BOOT_A_LEFT}" || setenv BOOT_A_LEFT 3
test -n "${BOOT_B_LEFT}" || setenv BOOT_B_LEFT 3

setenv slot
for s in ${BOOT_ORDER}; do
    if test -n "${slot}"; then
        true
    elif test "${s}" = A && test ${BOOT_A_LEFT} -gt 0; then
        setexpr BOOT_A_LEFT ${BOOT_A_LEFT} - 1
        setenv slot A
        setenv part 2
    elif test "${s}" = B && test ${BOOT_B_LEFT} -gt 0; then
        setexpr BOOT_B_LEFT ${BOOT_B_LEFT} - 1
        setenv slot B
        setenv part 3
    fi
done

if test -z "${slot}"; then
    echo "no slot has a try left, starting again"
    setenv BOOT_A_LEFT 3
    setenv BOOT_B_LEFT 3
    saveenv
    reset
fi

# Save the count before starting, so that a hang or a reset uses a try.
saveenv
echo "trying slot ${slot}: A has ${BOOT_A_LEFT} left, B has ${BOOT_B_LEFT}"
setenv bootargs "root=/dev/mmcblk0p${part} ro rootwait rauc.slot=${slot} panic=10"

# The device numbers, file names and kernel arguments depend on the board.
load mmc 0:${part} ${kernel_addr_r} /boot/Image
load mmc 0:${part} ${fdt_addr_r} /boot/board.dtb
booti ${kernel_addr_r} - ${fdt_addr_r}
reset   # reached only if the slot could not be started
