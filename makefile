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
	$(MAKE) -C mod-parsing-default/src all
	$(MAKE) -C odl all

clean:
	$(MAKE) -C src clean
	$(MAKE) -C mod-parsing-default/src clean
	$(MAKE) -C test clean
	$(MAKE) -C odl clean

install: all
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_caps.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_caps.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(DEST)/etc/amx/tr181-device/extensions/01_device-oopsmonitor_mapping.odl
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/$(COMPONENT).so $(DEST)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
ifeq ($(CONFIG_SAH_AMX_OOPSMONITOR_DEFAULT_PARSING),y)
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/mod-parsing-default.so $(DEST)/usr/lib/amx/modules/mod-parsing-default.so
endif
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(DEST)$(INITDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT)_reset.sh $(DEST)/usr/bin/reset_hard_$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT)_reset.sh $(DEST)/usr/bin/reset_soft_$(COMPONENT)
ifeq ($(CONFIG_SAH_AMX_OOPSMONITOR_DEFAULT_PARSING),y)
	$(INSTALL) -d -m 0755 $(DEST)/usr/lib/amx/modules
	ln -sfr $(DEST)/usr/lib/amx/modules/mod-parsing-default.so $(DEST)/usr/lib/amx/modules/mod-parsing.so
endif
	$(INSTALL) -d -m 0755 $(DEST)$(BINDIR)
	ln -sfr $(DEST)$(BINDIR)/amxrt $(DEST)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -d -m 0755 $(DEST)/$(INCLUDEDIR)
	$(INSTALL) -D -p -m 0644 include/*.h $(DEST)$(INCLUDEDIR)/
	sed -i "s/START=START_ORDER/START=$(CONFIG_SAH_AMX_OOPSMONITOR_ORDER)/" $(DEST)$(INITDIR)/$(COMPONENT)
	sed -i "s/STOP=STOP_ORDER/STOP=$(CONFIG_SAH_AMX_OOPSMONITOR_ORDER)/" $(DEST)$(INITDIR)/$(COMPONENT)

package: all
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_caps.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_caps.odl
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_mapping.odl $(PKGDIR)/etc/amx/tr181-device/extensions/01_device-oopsmonitor_mapping.odl
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/$(COMPONENT).so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
ifeq ($(CONFIG_SAH_AMX_OOPSMONITOR_DEFAULT_PARSING),y)
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/mod-parsing-default.so $(PKGDIR)/usr/lib/amx/modules/mod-parsing-default.so
endif
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(PKGDIR)$(INITDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT)_reset.sh $(PKGDIR)/usr/bin/reset_hard_$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT)_reset.sh $(PKGDIR)/usr/bin/reset_soft_$(COMPONENT)
ifeq ($(CONFIG_SAH_AMX_OOPSMONITOR_DEFAULT_PARSING),y)
	$(INSTALL) -d -m 0755 $(PKGDIR)/usr/lib/amx/modules
	rm -f $(PKGDIR)/usr/lib/amx/modules/mod-parsing.so
	ln -sfr $(PKGDIR)/usr/lib/amx/modules/mod-parsing-default.so $(PKGDIR)/usr/lib/amx/modules/mod-parsing.so
endif
	$(INSTALL) -d -m 0755 $(PKGDIR)$(BINDIR)
	rm -f $(PKGDIR)$(BINDIR)/$(COMPONENT)
	ln -sfr $(PKGDIR)$(BINDIR)/amxrt $(PKGDIR)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -d -m 0755 $(PKGDIR)/$(INCLUDEDIR)
	$(INSTALL) -D -p -m 0644 include/*.h $(PKGDIR)$(INCLUDEDIR)/
	cd $(PKGDIR) && $(TAR) -czvf ../$(COMPONENT)-$(VERSION).tar.gz .
	cp $(PKGDIR)../$(COMPONENT)-$(VERSION).tar.gz .
	make -C packages

changelog:
	$(call create_changelog)

doc:
	$(eval ODLFILES += odl/$(COMPONENT).odl)
	$(eval ODLFILES += odl/$(COMPONENT)_definition.odl)

	mkdir -p output/xml
	mkdir -p output/html
	mkdir -p output/confluence
	amxo-cg -Gxml,output/xml/$(COMPONENT).xml $(or $(ODLFILES), "")
	amxo-xml-to -x html -o output-dir=output/html -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml
	amxo-xml-to -x confluence -o output-dir=output/confluence -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml

test:
	$(MAKE) -C test run
	$(MAKE) -C mod-parsing-default/test run
	$(MAKE) -C test coverage
	$(MAKE) -C mod-parsing-default/test coverage

.PHONY: all clean changelog install package doc test
