QPI_HELLO_VERSION = 1.0
QPI_HELLO_SITE = $(BR2_EXTERNAL_QPIHELLO_PATH)/package/qpi-hello/src
QPI_HELLO_SITE_METHOD = local
QPI_HELLO_LICENSE = MIT
QPI_HELLO_LICENSE_FILES = LICENSE

define QPI_HELLO_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-o $(@D)/helloworld $(@D)/hello.c
endef

define QPI_HELLO_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/helloworld \
		$(TARGET_DIR)/opt/qpi-demo/helloworld
endef

$(eval $(generic-package))
