# Standalone native-LP64 Banshee build; independent of Cyclone.
# Repository revision audited: c19c449365671fa10acad6307a95ffffae86dc69
# Usage: make CYCLONE_SRC=/path/to/cyclone all check
SHELL := /bin/sh
CC ?= cc
AR ?= ar
CYCLONE_SRC ?= $(CURDIR)/upstream/cyclone
BSRC := $(CYCLONE_SRC)/library/banshee
RSRC := $(BSRC)/rlib
BUILD ?= $(CURDIR)/build
CPPFLAGS += -D_DEFAULT_SOURCE -DBANSHEE_ROLLBACK -Ddeletes= -Dtraditional= -Dsameregion= -Dparentptr= -I$(BSRC) -I$(RSRC)
CFLAGS ?= -O1 -g
CFLAGS += -std=gnu11 -fPIC -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter -Wno-ignored-qualifiers
LDFLAGS ?=
LDLIBS ?=

BANSHEE_FILES := \
 array banshee banshee_persist_kinds banshee_region_persist_kinds \
 bfix buffer epsilon-annotations flow-var flowrow-sort hash hash_bounds \
 hashset jcollection list persist regexp setif-sort setif-var \
 setst-sort setst-var stamp term-sort term-var termhash ufind \
 usage utils fn_ptrs
REGION_FILES := regions
BANSHEE_OBJS := $(addprefix $(BUILD)/banshee/,$(addsuffix .o,$(BANSHEE_FILES)))
REGION_OBJS := $(addprefix $(BUILD)/rlib/,$(addsuffix .o,$(REGION_FILES)))

.PHONY: all check check-map clean diagnostics
all: $(BUILD)/libbanshee64.a $(BUILD)/libbanshee-regions64.a
$(BUILD)/banshee/%.o: $(BSRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
$(BUILD)/rlib/%.o: $(RSRC)/%.c $(RSRC)/page_map64.inc $(RSRC)/translation_map64.inc
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
$(BUILD)/libbanshee64.a: $(BANSHEE_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^
$(BUILD)/libbanshee-regions64.a: $(REGION_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^
$(BUILD)/region_smoke: tests/region_smoke.c all
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< $(BUILD)/libbanshee-regions64.a $(LDLIBS) -o $@
$(BUILD)/engine_smoke: tests/engine_smoke.c all
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< $(BUILD)/libbanshee64.a $(BUILD)/libbanshee-regions64.a $(LDLIBS) -o $@
$(BUILD)/solver_smoke: tests/solver_smoke.c all
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< $(BUILD)/libbanshee64.a $(BUILD)/libbanshee-regions64.a $(LDLIBS) -o $@
check: $(BUILD)/region_smoke $(BUILD)/engine_smoke $(BUILD)/solver_smoke
	$(BUILD)/region_smoke
	$(BUILD)/engine_smoke
	$(BUILD)/solver_smoke
check-map:
	./tests/test_sparse_map.sh
	./tests/test_translation_map.sh
diagnostics: CPPFLAGS += -D_GNU_SOURCE
diagnostics: CFLAGS += -Wconversion -Wpointer-to-int-cast -Wint-to-pointer-cast -Wcast-align -Wformat=2
diagnostics: all
clean:
	rm -rf $(BUILD)
