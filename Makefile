include $(TOPDIR)/rules.mk

PKG_NAME:=mf269-led-controller
PKG_VERSION:=1.0.0
PKG_RELEASE:=3

PKG_LICENSE:=GPL-2.0-only
PKG_LICENSE_FILES:=LICENSE

include $(INCLUDE_DIR)/package.mk

define Package/mf269-led-controller
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=ZTE MF269 LED Controller
  DEPENDS:=+lua +luci-lib-nixio +uci +i2c-tools +kmod-i2c-core +kmod-leds-uleds +gpiod-tools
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
	$(INSTALL_BIN) ./files/usr/sbin/mf269-aw9106b-init-loop.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/usr/sbin/mf269-uled-save-loop.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/usr/sbin/mf269-uled-worker.lua $(1)/usr/sbin/

	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/etc/init.d/mf269-uleds $(1)/etc/init.d/
	$(INSTALL_BIN) ./files/etc/init.d/mf269-gpio54 $(1)/etc/init.d/

	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/etc/config/mf269-leds $(1)/etc/config/
endef

define Package/mf269-led-controller/postinst
#!/bin/sh
if [ -z "$${IPKG_INSTROOT}" ]; then
	if ! /usr/sbin/mf269-led-triggers; then
		logger -t mf269-led-controller "WARNING: default LED trigger setup failed"
	fi

	/etc/init.d/mf269-gpio54 enable || logger -t mf269-led-controller "WARNING: could not enable GPIO54 keeper"
	/etc/init.d/mf269-gpio54 start || logger -t mf269-led-controller "WARNING: could not start GPIO54 keeper"

	if ! /etc/init.d/mf269-uleds enable; then
		logger -t mf269-led-controller "WARNING: could not enable service"
	fi

	if ! /etc/init.d/mf269-uleds start; then
		logger -t mf269-led-controller "WARNING: could not start service"
	fi

	sleep 2

	if [ -x /etc/init.d/led ]; then
		/etc/init.d/led restart || logger -t mf269-led-controller "WARNING: LED service restart failed"
	fi
fi
exit 0
endef

$(eval $(call BuildPackage,mf269-led-controller))
