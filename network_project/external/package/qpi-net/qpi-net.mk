QPI_NET_VERSION = 1.0
QPI_NET_SITE = $(BR2_EXTERNAL_QPINET_PATH)/package/qpi-net/src
QPI_NET_SITE_METHOD = local
QPI_NET_LICENSE = MIT
QPI_NET_LICENSE_FILES = LICENSE

define QPI_NET_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/qpi-net \
		$(TARGET_DIR)/opt/qpi-demo/qpi-net
endef

$(eval $(generic-package))
