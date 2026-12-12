include $(TOPDIR)/rules.mk

PKG_NAME:=mf269-led-controller
PKG_VERSION:=0.1.0
PKG_RELEASE:=1

PKG_LICENSE:=GPL-2.0-only
PKG_LICENSE_FILES:=LICENSE

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)
PKG_BUILD_DEPENDS:=uci

include $(INCLUDE_DIR)/package.mk

define Package/mf269-led-controller
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=ZTE MF269 LED Controller
  DEPENDS:=+libuci +kmod-leds-uleds +kmod-i2c-core
endef

define Package/mf269-led-controller/description
  Userspace AW9106B LED controller for the ZTE MF269.
  Provides four independent Linux LED class devices.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/mf269-ledsd.c $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CPPFLAGS) $(TARGET_CFLAGS) \
		-Wall -Wextra -Werror \
		-o $(PKG_BUILD_DIR)/mf269-ledsd \
		$(PKG_BUILD_DIR)/mf269-ledsd.c \
		$(TARGET_LDFLAGS) -luci
endef

define Package/mf269-led-controller/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/mf269-ledsd $(1)/usr/sbin/mf269-ledsd
	$(INSTALL_BIN) ./files/usr/sbin/mf269-leds $(1)/usr/sbin/mf269-leds
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/mf269-leds.config $(1)/etc/config/mf269-leds
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/etc/init.d/mf269-leds $(1)/etc/init.d/mf269-leds

endef

$(eval $(call BuildPackage,mf269-led-controller))
