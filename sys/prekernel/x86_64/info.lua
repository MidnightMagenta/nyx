local mbl = require("mbuildlib")

local ldscript = mbl.bpath("prekernel/prekernel.lds")

mb.build({
	rule = "gen_ld_script",
	out = ldscript,
	inputs = mb.file("prekernel.ld"),
	implicit = mbl.bpath("include/autoconf.h"),
})

local pkinfo = {
	flags = {
		cflags = {
			"-mgeneral-regs-only",
			-- overrides the kernel's -mcmodel=kernel, which can't be used for PIC
			"-mcmodel=small",
		},
		asflags = {},
	},
	-- objcopy output target for the embedded kernel blob
	bfdname = "elf64-x86-64",
	link = ldscript,
}

return pkinfo
