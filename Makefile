include $(TOPDIR)/rules.mk

PKG_NAME:=mf269-led-controller
PKG_VERSION:=1.0.0
PKG_RELEASE:=2

PKG_LICENSE:=GPL-2.0-only
PKG_LICENSE_FILES:=LICENSE

include $(INCLUDE_DIR)/package.mk

define Package/mf269-led-controller
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=ZTE MF269 LED Controller
  DEPENDS:=+lua +luci-lib-nixio +uci +i2c-tools +kmod-i2c-core +kmod-leds-uleds
endef

define Package/mf269-led-controller/description
  Lua ULED controller for the AW9106B LEDs in the ZTE MF269.
endef

define Package/mf269-led-controller/conffiles
/etc/config/mf269-leds
endef

define Build/Compile
endef

define Package/mf269-led-controller/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/usr/sbin/mf269-leds $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/usr/sbin/mf269-led-triggers $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/usr/sbin/mf269-uled-save-loop.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/usr/sbin/mf269-uled-worker.lua $(1)/usr/sbin/

	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/etc/init.d/mf269-uleds $(1)/etc/init.d/

	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/etc/config/mf269-leds $(1)/etc/config/
endef

define Package/mf269-led-controller/postinst
#!/bin/sh
if [ -z "$${IPKG_INSTROOT}" ]; then
	/usr/sbin/mf269-led-triggers || exit 1
	/usr/sbin/mf269-leds enable || exit 1
	/etc/init.d/mf269-uleds enable
	/etc/init.d/mf269-uleds start
	sleep 2
	[ ! -x /etc/init.d/led ] || /etc/init.d/led restart
fi
exit 0
endef

$(eval $(call BuildPackage,mf269-led-controller))
