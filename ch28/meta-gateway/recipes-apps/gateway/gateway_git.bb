SUMMARY = "Sensor gateway services"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=68f4a784b6ea53200daa0004f3f0c8a9"

SRC_URI = "git://github.com/riscyriscy/embedded-linux-app-handbook.git;\
protocol=https;branch=main"
# For a release, name one commit here instead of following the branch.
SRCREV = "${AUTOREV}"
PV = "1.0+git"

inherit cmake systemd useradd

OECMAKE_SOURCEPATH = "${S}/gateway"
EXTRA_OECMAKE = "-DSYSTEMD_UNIT_DIR=${systemd_system_unitdir}"

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --user-group gateway"

SYSTEMD_SERVICE:${PN} = "gateway-acqd.service gateway-logd.service \
                         gateway-netd.service"

FILES:${PN} += "${nonarch_libdir}/sysusers.d"
