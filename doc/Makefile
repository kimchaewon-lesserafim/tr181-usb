include ../makefile.inc

DOC_DIR=../output/doc/
DOC_TITLE="TR181 USB Manager Data Model"
DOC_SUB_TITLE="USB Manager"

doc: doxygen xml html confluence

doxygen:
	@if command -v doxygen &> /dev/null; then \
		mkdir -p $(DOC_DIR)/xml; \
		doxygen doxy_config; \
	else \
		echo "doxygen could not be found"; \
	fi

xml:
	mkdir -p $(DOC_DIR)/xml
	@if command -v amxo-cg &> /dev/null; then \
		amxo-cg -Gxml,$(DOC_DIR)/xml ../odl/tr181-usb.odl; \
	else \
		echo "amxo-cg could not be found"; \
	fi

html: xml
	mkdir -p $(DOC_DIR)/html
	@if command -v amxo-xml-to &> /dev/null; then \
	amxo-xml-to -x html \
				-o output-dir=$(DOC_DIR)/html/ \
				-o title=$(DOC_TITLE) \
				-o version=$(VERSION) \
				-o sub-titel=$(DOC_SUB_TITLE) \
				$(DOC_DIR)/xml/*.xml; \
	else \
		echo "amxo-xml-to could not be found"; \
	fi

confluence: xml
	mkdir -p $(DOC_DIR)/confluence
	@if command -v amxo-xml-to &> /dev/null; then \
		amxo-xml-to -x confluence \
				-o output-dir=$(DOC_DIR)/confluence \
				-o title=$(DOC_TITLE) \
				-o version=$(VERSION) \
				-o sub-title=$(DOC_SUB_TITLE) \
				$(DOC_DIR)/xml/*.xml; \
	else \
		echo "amxo-xml-to could not be found"; \
	fi

clean:
	rm -rf $(DOC_DIR)

.PHONY: doxygen xml html confluence doc clean
