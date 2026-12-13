# Build instructions

> [!NOTE]
> Building this project requires the appropriate cross compiler for your target.

The Nyx kernel is built using the [Mbuild](https://github.com/MidnightMagenta/mbuild) build system. It is vendored, so installing it is not required; however, it is required to have GNU Make, Ninja, and a host C compiler installed.

Additionally, Python is required for the configuration step, and bash is required for certain pre/post build scripts.

During the first build, it is required to first configure the kernel. To do so, run `make ARCH=[your arch] CROSS_COMPILE=[cross prefix] menuconfig` or `make ARCH=[your arch] CROSS_COMPILE=[cross prefix] config`, and select the appropriate configuration. Alternatively, running `make ARCH=[your arch] CROSS_COMPILE=[cross prefix] CONFIGURATION=[default config] defconfig` may be used to load a default configuration.

Once the kernel is configured appropriately for your build, simply running `make ARCH=[your arch] CROSS_COMPILE=[cross prefix]` will build the kernel image, the initramfs, and an ISO image suitable for running in QEMU.

After the first build, specifying the `ARCH` and `CROSS_COMPILE` variables is not required, as they're cached in the project root.

To clean the build tree, you may use `make ninjaclean` to clean only the build files - this leaves the Ninja database and generated Ninja files alone. Alternatively, `make clean` can be used to remove the build directory completely - this will remove all build artifacts, the Ninja database, and Ninja files. Lastly, `make distclean` is available to restore the project directory to its "fresh" state, removing all cached files, config files, and so on. After running this, you will need to reconfigure the build again.

Additionally, for usage with language servers such as `clangd`, `make compdb` is provided to generate `compile_commands.json`.

To build the project documentation, `make docs` may be used.

## Example build from scratch

Assuming you have a cross compiler available, you may run the following commands to build the default version of the kernel for x86_64:

```
git clone https://github.com/MidnightMagenta/nyx.git
cd nyx
make ARCH="x86_64" CROSS_COMPILE="x86_64-elf-" CONFIGURATION="defconfig/basic_x86_64.default" defconfig
make ARCH="x86_64" CROSS_COMPILE="x86_64-elf-"
```

The final kernel image will be located in `build/sys/image`, the initramfs will be located in `build/initramfs.cpio`, and the ISO suitable for running in QEMU will be located in `build/nyxos.iso`.

## Project directory organization

The project is organized into several directories, which contain the following files:

- `sys` - contains the kernel code, as well as ABI headers
- `sbin` - contains the system binaries, such as `init`
- `bin` - contains user binaries, such as `ls`
- `lib` - contains userspace libraries, such as `libc`
- `contrib` - contains third-party code
- `tools` - contains host tools
- `docs` - contains documentation

## Kernel configuration

The kernel uses Kconfig (kconfiglib) for configuration. See [kconfiglib documentation](https://pypi.org/project/kconfiglib/) and [Linux Kconfig documentation](https://docs.kernel.org/kbuild/kconfig-language.html).

### Mbuild build files

For the generic Mbuild documentation, see [Mbuild documentation](https://github.com/MidnightMagenta/mbuild).

### Nyx-specific Mbuild functions

Nyx implements several Mbuild extensions specific to the Nyx build:

#### objtree

Provides the `objtree.compile()` function, similar to `mbl.compile()`, but places resulting objects under `opts.objdir` instead of the build directory.

#### sdirtable

The subdirectory table class, containing type checking for subdirectory declared options.

#### userlib

The userlib class, containing type checking for userspace library declared options, and linking binaries with declared libraries.

### Organization of the Mbuild files

The top-level Mbuild file includes as subprojects the directories `sys`, `bin`, `sbin`, `lib`, and declares rules and edges for building the initramfs and the package ISO.

The subdirectory Mbuild files manage the build in specific manners, depending on the final linking output.

The `sys` Mbuild file is responsible for building the full `image` (prekernel + vmnyx) artifact. `bin` and `sbin` Mbuild files are responsible for building individual binaries, placing them under `build/[bin|sbin]`. The `lib` Mbuild file is responsible for building and registering userspace libraries.

#### `sys` Mbuild files

The `sys` Mbuild file collects all object files from each subdirectory, and performs the final link, as well as the embedding of the kernel inside the prekernel image.

Within each subdirectory, the template Mbuild file for generic code is:

```lua
local mbl = require("mbuildlib")
local sdirt = require("sdirtable")

local c_srcs = mbl.files({
	"foo.c",
    "bar.c",
})

local subdir_info = sdirt.new()
subdir_info:add(mbl.compile("cc", c_srcs, G_kernel_opts))

return subdir_info
```

The template Mbuild file for arch-specific code is:

```lua
local mbl = require("mbuildlib")
local sdirt = require("sdirtable")

local c_srcs = mbl.files({
	"foo.c",
})
local asm_srcs = mbl.files({
    "bar.S",
})

local subdir_info = sdirt.new()
subdir_info:add(mbl.compile("cc", c_srcs, G_kernel_opts))
subdir_info:add(mbl.compile("as", asm_srcs, G_kernel_opts))

return subdir_info
```

Addition of a new subdirectory requires updating the `subdirs` variable in `sys/Mbuild` with the new directory name.

Each subdirectory Mbuild file may itself contain subdirectories; in such a case, it shall declare a `local subdirs = {}` variable, and call `sdirt.collect(subdirs)`, and then `sdirt.merge()` on its output, and its own subdir table.

#### `sbin` and `bin` Mbuild files

The `sbin` and `bin` Mbuild files collect all userspace binaries, and are responsible for linking them based on information provided by the subdirectory with the same name as the binary.

Adding a new `sbin` or `bin` binary requires editing the `progs` variable in `sbin/Mbuild`. The format of each entry in that list is `{name, libs = {liba, libb}}`. The binary will be linked with each of the libs.

The `sbin` and `bin` template Mbuild file is:

```lua
local mbl = require("mbuildlib")
local sdirt = require("sdirtable")
local objtree = require("objtree")

local c_srcs = mbl.files({
	"foo.c",
})
local asm_srcs = mbl.files({
    "bar.S"
})

local subdir_info = sdirt.new()
subdir_info:add(objtree.compile("cc", c_srcs, G_sbin_opts))
subdir_info:add(objtree.compile("as", asm_srcs, G_sbin_opts))

return subdir_info
```

#### `lib` Mbuild files

The `lib` Mbuild file is responsible for linking and registering libraries which may be linked against by `bin` and `sbin` binaries. The `lib` Mbuild file MUST be executed before `sbin` and `bin` Mbuild files.

The `lib` template Mbuild file is:

```lua
local mbl = require("mbuildlib")
local objtree = require("objtree")
local userlib = require("userlib")

local c_srcs = mbl.files({
	"foo.c",
})
local asm_srcs = mbl.files({
    "bar.c"
})

-- if the lib provides its own crt0. Two libraries providing a crt0 may not be linked to the same executable
local crt0_srcs = mbl.files({
	("arch/%s/crt0.S"):format(Arch),
})

local lib = userlib.new({
	include = mbl.files({ "include" }),
})
local opts = userlib.compile_opts(G_lib_registry, lib, G_lib_opts)

lib:add(objtree.compile("cc", c_srcs, opts))
lib:add(objtree.compile("as", asm_srcs, opts))
lib:crt("crt0", { head = objtree.compile("as", crt0_srcs, opts) })

return lib
```
