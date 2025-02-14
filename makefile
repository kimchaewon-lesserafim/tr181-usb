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

# Defautl USB device detection module
EVENT2USB_MOD = hotplug2usb

ifeq ($(CONFIG_AMX_TR181_USB_BUSYBOX_MDEV_OPTIONS),y)
EVENT2USB_MOD = mdev2usb
endif

# targets
all:
	$(MAKE) -C src all
	$(MAKE) -C $(EVENT2USB_MOD)/src all

clean:
	$(MAKE) -C src clean
	$(MAKE) -C test clean
	$(MAKE) -C doc clean
	$(MAKE) -C $(EVENT2USB_MOD)/src clean

install: all
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/$(COMPONENT).so $(DEST)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0766 output/$(MACHINE)/event2usb $(DEST)/usr/bin/event2usb
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(DEST)/etc/amx/tr181-device/extensions/01_device-usb_mapping.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_interface.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_interface.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_port.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_port.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usbhosts.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_usbhosts.odl
	$(INSTALL) -D -p -m 0644 odl/extensions/$(COMPONENT)_usp.odl $(DEST)/etc/amx/$(COMPONENT)/extensions/$(COMPONENT)_usp.odl
	$(INSTALL) -d -m 0755 $(DEST)//etc/amx/$(COMPONENT)/defaults.d
	$(foreach odl,$(wildcard odl/defaults.d/*.odl), $(INSTALL) -D -p -m 0644 $(odl) $(DEST)/etc/amx/$(COMPONENT)/defaults.d/;)
ifeq ($(CONFIG_AMX_TR181_USB_BUSYBOX_MDEV_OPTIONS),y)
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev_conf.sh $(DEST)/etc/mdev.conf
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev.sh $(DEST)$(INITDIR)/mdev
else
	$(INSTALL) -d -m 0755 $(DEST)/etc/hotplug.d
	$(INSTALL) -d -m 0755 $(DEST)/etc/hotplug.d/block
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/block/50-usb-disk.sh $(DEST)/etc/hotplug.d/block/50-usb-disk
	$(INSTALL) -d -m 0755 $(DEST)/etc/hotplug.d/tty
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/tty/50-usb-tty.sh $(DEST)/etc/hotplug.d/tty/50-usb-tty
	$(INSTALL) -d -m 0755 $(DEST)/etc/hotplug.d/usb
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/usb/50-usb-host.sh $(DEST)/etc/hotplug.d/usb/50-usb-host
endif
	$(INSTALL) -D -p -m 0660 acl/admin/$(COMPONENT).json $(DEST)$(ACLDIR)/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/untrusted/$(COMPONENT).json $(DEST)$(ACLDIR)/untrusted/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/cwmp/$(COMPONENT).json $(DEST)$(ACLDIR)/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(DEST)$(BINDIR)
	ln -sfr $(DEST)$(BINDIR)/amxrt $(DEST)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(DEST)$(INITDIR)/$(COMPONENT)

package: all
	$(INSTALL) -D -p -m 0755 output/$(MACHINE)/$(COMPONENT).so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0766 output/$(MACHINE)/event2usb $(PKGDIR)/usr/bin/event2usb
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(PKGDIR)/etc/amx/tr181-device/extensions/01_device-usb_mapping.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_interface.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_interface.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_port.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_port.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usbhosts.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_usbhosts.odl
	$(INSTALL) -D -p -m 0644 odl/extensions/$(COMPONENT)_usp.odl $(PKGDIR)/etc/amx/$(COMPONENT)/extensions/$(COMPONENT)_usp.odl
	$(INSTALL) -d -m 0755 $(PKGDIR)//etc/amx/$(COMPONENT)/defaults.d
	$(INSTALL) -D -p -m 0644 odl/defaults.d/*.odl $(PKGDIR)/etc/amx/$(COMPONENT)/defaults.d/
ifeq ($(CONFIG_AMX_TR181_USB_BUSYBOX_MDEV_OPTIONS),y)
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev_conf.sh $(PKGDIR)/etc/mdev.conf
	$(INSTALL) -D -p -m 0755 scripts/files/mdev/mdev.sh $(PKGDIR)$(INITDIR)/mdev
else
	$(INSTALL) -d -m 0755 $(PKGDIR)/etc/hotplug.d
	$(INSTALL) -d -m 0755 $(PKGDIR)/etc/hotplug.d/block
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/block/50-usb-disk.sh $(PKGDIR)/etc/hotplug.d/block/50-usb-disk
	$(INSTALL) -d -m 0755 $(PKGDIR)/etc/hotplug.d/tty
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/tty/50-usb-tty.sh $(PKGDIR)/etc/hotplug.d/tty/50-usb-tty
	$(INSTALL) -d -m 0755 $(PKGDIR)/etc/hotplug.d/usb
	$(INSTALL) -D -p -m 0755 scripts/files/hotplug/usb/50-usb-host.sh $(PKGDIR)/etc/hotplug.d/usb/50-usb-host
endif
	$(INSTALL) -D -p -m 0660 acl/admin/$(COMPONENT).json $(PKGDIR)$(ACLDIR)/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/untrusted/$(COMPONENT).json $(PKGDIR)$(ACLDIR)/untrusted/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/cwmp/$(COMPONENT).json $(PKGDIR)$(ACLDIR)/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(PKGDIR)$(BINDIR)
	ln -sfr $(PKGDIR)$(BINDIR)/amxrt $(PKGDIR)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(PKGDIR)$(INITDIR)/$(COMPONENT)
	cd $(PKGDIR) && $(TAR) -czvf ../$(COMPONENT)-$(VERSION).tar.gz .
	cp $(PKGDIR)../$(COMPONENT)-$(VERSION).tar.gz .
	make -C packages

changelog:
	$(call create_changelog)

doc:
	$(MAKE) -C doc doc

	$(eval ODLscripts/files += odl/$(COMPONENT).odl)
	$(eval ODLscripts/files += odl/$(COMPONENT)_definition.odl)
	# expand/substitute source wildcard instead of using destination directory: the destination directory can contain scripts/files from another artifact not intended for pcb_docgen use
	$(eval ODLscripts/files += $(wildcard odl/defaults.d/*.odl))

	mkdir -p output/xml
	mkdir -p output/html
	mkdir -p output/confluence
	amxo-cg -Gxml,output/xml/$(COMPONENT).xml $(or $(ODLscripts/files), "")
	amxo-xml-to -x html -o output-dir=output/html -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml
	amxo-xml-to -x confluence -o output-dir=output/confluence -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml

test:
	$(MAKE) -C test run
	$(MAKE) -C test coverage

.PHONY: all clean changelog install package doc test
