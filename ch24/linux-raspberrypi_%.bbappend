# meta-gateway/recipes-kernel/linux/linux-raspberrypi_%.bbappend
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://gateway.cfg"
