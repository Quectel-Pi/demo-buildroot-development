QPI_MEDIA_VERSION = 1.0
QPI_MEDIA_SITE = $(BR2_EXTERNAL_QPIMEDIA_PATH)/package/qpi-media/src
QPI_MEDIA_SITE_METHOD = local
QPI_MEDIA_LICENSE = MIT
QPI_MEDIA_LICENSE_FILES = LICENSE

define QPI_MEDIA_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/qpi-media \
		$(TARGET_DIR)/opt/qpi-demo/qpi-media
endef

$(eval $(generic-package))
