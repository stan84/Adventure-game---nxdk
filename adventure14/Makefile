XBE_TITLE = adventure14
GEN_XISO = $(XBE_TITLE).iso
SRCS = $(wildcard $(CURDIR)/src/*.c) $(wildcard $(CURDIR)/src/*/*.c)
NXDK_DIR ?= $(HOME)/nxdk
NXDK_SDL = y
CFLAGS += -Wall

all_local: assets all

include $(NXDK_DIR)/Makefile

assets:
	@mkdir -p $(OUTPUT_DIR)
	@cp -r $(CURDIR)/data $(CURDIR)/fonts $(CURDIR)/gfx $(CURDIR)/music $(CURDIR)/sound $(CURDIR)/ATTRIBUTIONS.txt $(OUTPUT_DIR)/

.PHONY: assets all_local
.DEFAULT_GOAL := all_local
$(GEN_XISO): assets
