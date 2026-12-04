QPI_LED_VERSION = 1.0
QPI_LED_SITE = $(BR2_EXTERNAL_QPIBSP_PATH)/package/qpi-led/src
QPI_LED_SITE_METHOD = local
QPI_LED_LICENSE = MIT
QPI_LED_LICENSE_FILES = LICENSE

define QPI_LED_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-o $(@D)/led-blink $(@D)/led_blink.c
endef

define QPI_LED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/led-blink \
		$(TARGET_DIR)/opt/qpi-demo/led-blink
endef

$(eval $(generic-package))
