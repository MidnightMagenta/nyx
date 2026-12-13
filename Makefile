MAKEFLAGS += --no-print-directory

TOPDIR := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))

BUILD     ?= build
PYTHON    ?= python3
NINJA     ?= ninja
NINJAARGS ?=
DOXYGEN   ?= doxygen
SPHINX    ?= $(PYTHON) -m sphinx
DOCS_DIR  ?= $(BUILD)/docs

MBUILD_DIR := tools/mbuild
MBUILD     := $(MBUILD_DIR)/mbuild
KCONFIGLIB := contrib/kconfiglib

ARCH          ?= $(shell cat .arch 2>/dev/null)
CROSS_COMPILE ?= $(shell cat .cross_compile 2>/dev/null)
export ARCH CROSS_COMPILE

NINJA_TARGETS := vmnyx image initramfs sbin package
NINJA_COMPDB_RULES := cc

ifeq ($(abspath $(BUILD)),$(TOPDIR))
$(error BUILD must not be the source directory)
endif

.PHONY: all build mbuild config menuconfig clean distclean check-arch FORCE $(NINJA_TARGETS) \
	ninjaclean compdb docs

all: build

check-arch:
	@test -n "$(ARCH)" || { echo "error: ARCH is not set and no .arch cache found" >&2; exit 1; }

# --------------------------------
# configuration
# --------------------------------

config: check-arch
	$(PYTHON) $(KCONFIGLIB)/oldconfig.py Kconfig

menuconfig: check-arch
	$(PYTHON) $(KCONFIGLIB)/menuconfig.py Kconfig

defconfig: check-arch
	$(PYTHON) $(KCONFIGLIB)/defconfig.py $(CONFIGURATION)

.config:
	@echo "error: no .config found, run 'make config' or 'make menuconfig' first" >&2
	@exit 1

compile_commands.json: $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) -t compdb cc > $@

compdb: compile_commands.json

# --------------------------------
# build
# --------------------------------

$(MBUILD): FORCE
	$(MAKE) -s -C $(MBUILD_DIR) all

mbuild: $(MBUILD)

$(BUILD)/build.ninja: $(MBUILD) .config | check-arch
	@mkdir -p $(BUILD)
	$(MBUILD) -C $(BUILD) $(TOPDIR)/Mbuild

build: $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) $(NINJAARGS)

$(NINJA_TARGETS): $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) $(NINJAARGS) $@

# --------------------------------
# documentation
# --------------------------------

# Doxygen parses the C sources into XML, which Sphinx (through Breathe) turns
# into a Read the Docs style site together with the Markdown pages in docs/.
# Settings from docs/Doxyfile are kept, only the output directory is overridden.
docs:
	@mkdir -p $(DOCS_DIR)/doxygen
	{ cat docs/Doxyfile; echo "OUTPUT_DIRECTORY = $(abspath $(DOCS_DIR))/doxygen"; } | $(DOXYGEN) -
	NYX_DOXYGEN_XML=$(abspath $(DOCS_DIR))/doxygen/xml \
		$(SPHINX) -q -b html -d $(DOCS_DIR)/doctrees docs $(DOCS_DIR)/html
	@echo "documentation written to $(DOCS_DIR)/html/index.html"

# --------------------------------
# cleanup
# --------------------------------

ninjaclean: $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) -t clean

clean:
	rm -rf $(BUILD)

distclean: clean
	rm -f .config .config.old .arch .cross_compile compile_commands.json

FORCE:
