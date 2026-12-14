QPI_AI_VERSION = 1.0
QPI_AI_SITE = $(BR2_EXTERNAL_QPIAI_PATH)/package/qpi-ai/src
QPI_AI_SITE_METHOD = local
QPI_AI_DEPENDENCIES = rknpu2
QPI_AI_LICENSE = MIT
QPI_AI_LICENSE_FILES = LICENSE

define QPI_AI_BUILD_CMDS
	$(TARGET_CXX) $(TARGET_CXXFLAGS) $(TARGET_LDFLAGS) -std=c++11 -O2 \
		-I$(STAGING_DIR)/usr/include/rknn \
		-o $(@D)/qpi-ai-demo $(@D)/qpi_ai_demo.cc \
		-L$(STAGING_DIR)/usr/lib -lrknnrt -lm
endef

define QPI_AI_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/qpi-ai \
		$(TARGET_DIR)/opt/qpi-demo/qpi-ai
	$(INSTALL) -D -m 0755 $(@D)/qpi-ai-demo \
		$(TARGET_DIR)/opt/qpi-demo/qpi-ai-demo
	# 参考图片统一放在 /opt/qpi-demo/images
	$(INSTALL) -D -m 0644 $(@D)/images/bus.jpg \
		$(TARGET_DIR)/opt/qpi-demo/images/bus.jpg
	if [ -f $(TARGET_DIR)/usr/share/model/cat_224x224.jpg ]; then \
		$(INSTALL) -D -m 0644 $(TARGET_DIR)/usr/share/model/cat_224x224.jpg \
			$(TARGET_DIR)/opt/qpi-demo/images/cat_224x224.jpg; \
	fi
	if [ -f $(TARGET_DIR)/usr/share/model/dog_224x224.jpg ]; then \
		$(INSTALL) -D -m 0644 $(TARGET_DIR)/usr/share/model/dog_224x224.jpg \
			$(TARGET_DIR)/opt/qpi-demo/images/dog_224x224.jpg; \
	fi
endef

$(eval $(generic-package))
