local _, filepath = ...
mb.track(filepath)

local mbl = require("mbuildlib")

---@class userlib
local M = {}

local function listify(x)
	if type(x) == "string" then
		return { x }
	end
	return x or {}
end

---@class (exact) userlib.Crt
---@field head string[] Objects linked before the program's objects (crt0.o, crti.o, ...)
---@field tail string[] Objects linked after everything else (crtn.o, ...)

---@class (exact) userlib.Spec
---@field include? string|string[] Include directories exported to consumers (and to the lib's own sources)
---@field deps? string|string[] Names of libraries this library depends on

---@class (exact) userlib.Lib
---@field objs string[]
---@field cflags string Include flags exported to consumers
---@field deps string[]
---@field crts table<string, userlib.Crt>
---@field default_crt string?
---@field archive string?
---@field add fun(self: userlib.Lib, list: string[])
---@field crt fun(self: userlib.Lib, name: string, crt: { head?: string[], tail?: string[], default?: boolean })

local methods = {}

---@param self userlib.Lib
---@param list string[]
function methods.add(self, list)
	table.move(list, 1, #list, #self.objs + 1, self.objs)
end

---declare a crt variant provided by the library. a library declaring a single variant
---uses it as its default, otherwise one of them has to be marked default
---@param self userlib.Lib
---@param name string
---@param crt { head?: string[], tail?: string[], default?: boolean }
function methods.crt(self, name, crt)
	if self.crts[name] then
		error("crt '" .. name .. "' declared twice", 2)
	end
	self.crts[name] = { head = listify(crt.head), tail = listify(crt.tail) }
	if crt.default then
		if self.default_crt then
			error("crts '" .. self.default_crt .. "' and '" .. name .. "' are both marked default", 2)
		end
		self.default_crt = name
	end
end

local mt = { __index = methods }

---must be called from within the library's own project, so that include paths resolve
---@param spec userlib.Spec?
---@return userlib.Lib
function M.new(spec)
	spec = spec or {}
	return setmetatable({
		objs = {},
		cflags = mbl.incl(listify(spec.include)),
		deps = listify(spec.deps),
		crts = {},
		default_crt = nil,
		archive = nil,
	}, mt)
end

---@class (exact) userlib.Registry
---@field libs table<string, userlib.Lib>

---@return userlib.Registry
function M.registry()
	return { libs = {} }
end

---@param reg userlib.Registry
---@param name string
---@param lib userlib.Lib
function M.register(reg, name, lib)
	if reg.libs[name] then
		error("library '" .. name .. "' registered twice", 2)
	end
	if not lib.default_crt then
		local only
		for n in pairs(lib.crts) do
			if only then
				error("library '" .. name .. "' provides several crts but none is marked default", 2)
			end
			only = n
		end
		lib.default_crt = only
	end
	reg.libs[name] = lib
end

---walk names and their dependencies, returning the libraries dependents first, the order
---a static link needs them in
---@param reg userlib.Registry
---@param names string[]
---@param from string
---@return userlib.Lib[]
local function link_order(reg, names, from)
	local post, state = {}, {}
	local function visit(name, by)
		local lib = reg.libs[name]
		if not lib then
			error(("unknown library '%s' required by %s"):format(name, by), 4)
		end
		if state[name] == "done" then
			return
		end
		if state[name] == "visiting" then
			error("dependency cycle through library '" .. name .. "'", 4)
		end
		state[name] = "visiting"
		for _, d in ipairs(lib.deps) do
			visit(d, "library '" .. name .. "'")
		end
		state[name] = "done"
		post[#post + 1] = lib
	end

	for _, name in ipairs(names) do
		visit(name, from)
	end

	local order = {}
	for i = #post, 1, -1 do
		order[#order + 1] = post[i]
	end
	return order
end

---@param libs userlib.Lib[]
---@return string
local function cflags_of(libs)
	local flags = {}
	for _, lib in ipairs(libs) do
		if lib.cflags ~= "" then
			flags[#flags + 1] = lib.cflags
		end
	end
	return table.concat(flags, " ")
end

---@class (exact) userlib.Link
---@field head string[] crt objects to link before the program's objects
---@field tail string[] crt objects to link last
---@field archives string[] Library archives, dependents before their dependencies
---@field cflags string Include flags of all the linked libraries

---resolve the libraries a program links against. each pick is either "name", which also
---selects the library's default crt (if it has one), or "name:crt", selecting a specific
---crt variant. at most one picked library may provide a crt; libraries pulled in as
---dependencies only contribute their archive and headers
---@param reg userlib.Registry
---@param picks string|string[]
---@return userlib.Link
function M.resolve(reg, picks)
	local picked = {}
	local crt, crt_owner

	for _, pick in ipairs(listify(picks)) do
		local name, variant = pick:match("^([^:]+):?(.*)$")
		local lib = name and reg.libs[name]
		if not lib then
			error("unknown library '" .. tostring(name or pick) .. "'", 2)
		end
		if picked[name] then
			error("library '" .. name .. "' picked twice", 2)
		end
		picked[#picked + 1] = name
		picked[name] = true

		if variant ~= "" and not lib.crts[variant] then
			error("library '" .. name .. "' has no crt '" .. variant .. "'", 2)
		end
		local want = variant ~= "" and variant or lib.default_crt
		if want then
			if crt then
				error(("libraries '%s' and '%s' both provide a crt"):format(crt_owner, name), 2)
			end
			crt, crt_owner = lib.crts[want], name
		end
	end

	local order = link_order(reg, picked, "program")

	local archives = {}
	for _, lib in ipairs(order) do
		if lib.archive then
			archives[#archives + 1] = lib.archive
		end
	end

	return {
		head = crt and crt.head or {},
		tail = crt and crt.tail or {},
		archives = archives,
		cflags = cflags_of(order),
	}
end

---compile options for a library's own sources, adding its include flags and those of
---its dependencies to base. dependencies have to be registered before the library
---@param reg userlib.Registry
---@param lib userlib.Lib
---@param base objtree.CompileOpts
---@return objtree.CompileOpts
function M.compile_opts(reg, lib, base)
	local extra = {}
	for _, f in ipairs({ lib.cflags, cflags_of(link_order(reg, lib.deps, "library")) }) do
		if f ~= "" then
			extra[#extra + 1] = f
		end
	end
	if #extra == 0 then
		return base
	end

	local opts = {}
	for k, v in pairs(base) do
		opts[k] = v
	end
	opts.vars = {}
	for k, v in pairs(base.vars or {}) do
		opts.vars[k] = v
	end
	opts.vars.cflags = (opts.vars.cflags or "$cflags") .. " " .. table.concat(extra, " ")
	return opts
end

return M
