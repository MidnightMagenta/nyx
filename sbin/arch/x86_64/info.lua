local mba = require("mbauxlib")
local mbl = require("mbuildlib")
local crt0 =
	mb.rel(mba.single(mb.build({ rule = "as", out = mbl.bpath(mb.file("crt0.o")), inputs = mb.file("crt0.S") })))

print(crt0)

local archinfo = {
	flags = {
		cflags = {
			"-m64",
			"-mno-sse",
			"-mno-mmx",
			"-msoft-float",
		},
	},
	link = mb.file("user.ld"),
	crt0 = crt0,
}

return archinfo
