include makefile.inc

NOW = $(shell date +"%Y-%m-%d(%H:%M:%S %z)")

# Extra destination directories
PKGDIR = ./output/$(MACHINE)/pkg/

define create_changelog
	@$(ECHO) "Update changelog"
	mv CHANGELOG.md CHANGELOG.md.bak
	head -n 9 CHANGELOG.md.bak > CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	$(ECHO) "## Release $(VERSION) - $(NOW)" >> CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	$(GIT) log --pretty=format:"- %s" $$($(GIT) describe --tags | grep -v "merge" | cut -d'-' -f1)..HEAD  >> CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	tail -n +10 CHANGELOG.md.bak >> CHANGELOG.md
	rm CHANGELOG.md.bak
endef

# targets
all:
	$(MAKE) -C src all
	$(MAKE) -C mod-usb-filter/src all
	$(MAKE) -C hotplug2usb/src all
ifeq ($(CONFIG_AMX_TR181_USB_BUSYBOX_MDEV_OPTIONS),y)
	$(MAKE) -C mdev2usb/src all
endif

clean:
	$(MAKE) -C src clean
	$(MAKE) -C mod-usb-filter/src clean
	$(MAKE) -C test clean
	$(MAKE) -C doc clean
	$(MAKE) -C hotplug2usb/src clean
	$(MAKE) -C mdev2usb/src clean

install: all
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/$(COMPONENT).so $(DEST)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0766 output/$(MACHINE)/event2usb $(DEST)/usr/bin/event2usb
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/mod-usb-filter.so $(DEST)/usr/lib/amx/$(COMPONENT)/modules/mod-usb-filter.so
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 mod-usb-filter/odl/mod-usb-filter.odl $(DEST)/etc/amx/$(COMPONENT)/modules/mod-usb-filter.odl
	$(INSTALL) -D -p -m 0644 mod-usb-filter/odl/mod-usb-filter-definition.odl $(DEST)/etc/amx/$(COMPONENT)/modules/mod-usb-filter-definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_interface.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_interface.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_port.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_port.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usbhosts.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_usbhosts.odl
	$(INSTALL) -D -p -m 0644 odl/extensions/$(COMPONENT)_usp.odl $(DEST)/etc/amx/$(COMPONENT)/extensions/$(COMPONENT)_usp.odl
	$(INSTALL) -d -m 0755 $(DEST)//etc/amx/$(COMPONENT)/defaults.d
	$(foreach odl,$(wildcard odl/defaults.d/*.odl), $(INSTALL) -D -p -m 0644 $(odl) $(DEST)/etc/amx/$(COMPONENT)/defaults.d/;)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(DEST)/etc/amx/tr181-device/extensions/01_device-usb_mapping.odl
	$(INSTALL) -D -p -m 0755 scripts/trigger-usb-events.sh $(DEST)/usr/sbin/trigger-usb-events
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev_conf.sh $(DEST)/etc/mdev.conf
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev.sh $(DEST)/etc/init.d/mdev
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/block/50-usb-disk.sh $(DEST)/etc/hotplug.d/block/50-usb-disk
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/tty/50-usb-tty.sh $(DEST)/etc/hotplug.d/tty/50-usb-tty
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/usb/50-usb-host.sh $(DEST)/etc/hotplug.d/usb/50-usb-host
	$(INSTALL) -D -p -m 0644 acl/admin/$(COMPONENT).json $(DEST)/etc/acl/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0644 acl/untrusted/$(COMPONENT).json $(DEST)/etc/acl/untrusted/$(COMPONENT).json
	$(INSTALL) -D -p -m 0644 acl/cwmp/$(COMPONENT).json $(DEST)/etc/acl/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(DEST)$(BINDIR)
	ln -sfr $(DEST)$(BINDIR)/amxrt $(DEST)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(DEST)$(INITDIR)/$(COMPONENT)

package: all
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/$(COMPONENT).so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0766 output/$(MACHINE)/event2usb $(PKGDIR)/usr/bin/event2usb
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/mod-usb-filter.so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/modules/mod-usb-filter.so
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_filter.odl $(PKGDIR)/etc/amx/$(COMPONENT)/modules/mod-usb-filter.odl
	$(INSTALL) -D -p -m 0644 mod-usb-filter/odl/mod-usb-filter-definition.odl $(PKGDIR)/etc/amx/$(COMPONENT)/modules/mod-usb-filter-definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_interface.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_interface.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_port.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_port.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usbhosts.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_usbhosts.odl
	$(INSTALL) -D -p -m 0644 odl/extensions/$(COMPONENT)_usp.odl $(PKGDIR)/etc/amx/$(COMPONENT)/extensions/$(COMPONENT)_usp.odl
	$(INSTALL) -d -m 0755 $(PKGDIR)//etc/amx/$(COMPONENT)/defaults.d
	$(INSTALL) -D -p -m 0644 odl/defaults.d/*.odl $(PKGDIR)/etc/amx/$(COMPONENT)/defaults.d/
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(PKGDIR)/etc/amx/tr181-device/extensions/01_device-usb_mapping.odl
	$(INSTALL) -D -p -m 0755 scripts/trigger-usb-events.sh $(PKGDIR)/usr/sbin/trigger-usb-events
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev_conf.sh $(PKGDIR)/etc/mdev.conf
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev.sh $(PKGDIR)/etc/init.d/mdev
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/block/50-usb-disk.sh $(PKGDIR)/etc/hotplug.d/block/50-usb-disk
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/tty/50-usb-tty.sh $(PKGDIR)/etc/hotplug.d/tty/50-usb-tty
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/usb/50-usb-host.sh $(PKGDIR)/etc/hotplug.d/usb/50-usb-host
	$(INSTALL) -D -p -m 0644 acl/admin/$(COMPONENT).json $(PKGDIR)/etc/acl/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0644 acl/untrusted/$(COMPONENT).json $(PKGDIR)/etc/acl/untrusted/$(COMPONENT).json
	$(INSTALL) -D -p -m 0644 acl/cwmp/$(COMPONENT).json $(PKGDIR)/etc/acl/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(PKGDIR)$(BINDIR)
	rm -f $(PKGDIR)$(BINDIR)/$(COMPONENT)
	ln -sfr $(PKGDIR)$(BINDIR)/amxrt $(PKGDIR)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(PKGDIR)$(INITDIR)/$(COMPONENT)
	cd $(PKGDIR) && $(TAR) -czvf ../$(COMPONENT)-$(VERSION).tar.gz .
	cp $(PKGDIR)../$(COMPONENT)-$(VERSION).tar.gz .
	make -C packages

changelog:
	$(call create_changelog)

doc:
	$(MAKE) -C doc doc

	$(eval ODLFILES += odl/$(COMPONENT)_definition.odl)

	mkdir -p output/xml
	mkdir -p output/html
	mkdir -p output/confluence
	amxo-cg -Gxml,output/xml/$(COMPONENT).xml $(or $(ODLFILES), "")
	amxo-xml-to -x html -o output-dir=output/html -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml
	amxo-xml-to -x confluence -o output-dir=output/confluence -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml

test:
	$(MAKE) -C mod-usb-filter/test run
	$(MAKE) -C mod-usb-filter/test coverage
	$(MAKE) -C test run
	$(MAKE) -C test coverage

.PHONY: all clean changelog install package doc test