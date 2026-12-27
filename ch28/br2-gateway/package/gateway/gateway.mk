GATEWAY_VERSION = 1.0
# The repository that holds this br2-external tree
GATEWAY_SITE = $(BR2_EXTERNAL_GATEWAY_PATH)/../..
GATEWAY_SITE_METHOD = local
GATEWAY_SUBDIR = gateway
GATEWAY_LICENSE = MIT
GATEWAY_LICENSE_FILES = LICENSE

# user uid group gid password home shell groups comment
define GATEWAY_USERS
	gateway -1 gateway -1 * - - - Sensor gateway
endef

$(eval $(cmake-package))
