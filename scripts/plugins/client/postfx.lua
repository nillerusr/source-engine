-- postfx.lua
-- Client-side control panel for the shim's CPU post-processing pipeline.
--
-- The shim reads an ABSOLUTE path (default /sdcard/ReShade/reshade.cfg,
-- override with SRCENG_POSTFX_CFG).  Source's Lua sandbox can only write inside
-- scripts/plugins/data/, so this plugin keeps its own copy and you must link it
-- once to the shim, either by:
--   A)  SRCENG_POSTFX_CFG=<mod absolute dir>/scripts/plugins/data/reshade.cfg   or
--   B)  adb shell "mkdir -p /sdcard/ReShade && ln -sf /sdcard/ReShade/reshade.cfg <same absolute path>"  (run once)
--
-- Usage (in-game console after `plugin.load postfx`):
--   postfx_apply                    apply saved settings / rewrite config
--   postfx set ColorCorrection saturation 1.30
--   postfx on  LUT
--   postfx off Sharpen
--   postfx get

local M = {}
M.cfgPath = "scripts/plugins/data/reshade.cfg"
M.value = {}

local function readCurrent()
    local contents = plugin.file.read(M.cfgPath)
    local out = {}
    if contents then
        local section = "Global"
        for line in (contents .. "\n"):gmatch("([^\n]*)\n") do
            local plain = line:gsub("%s+$", "")
            if plain:sub(1, 1) == "[" then
                section = plain:gsub("[%[%]]", "")
                out[section] = out[section] or {}
            else
                local key, val = plain:match("^(%S+)%s*=%s*(%S+)")
                if key then out[section] = out[section] or {}; out[section][key] = val end
            end
        end
    end
    return out
end

local function defaults()
    return {
        ColorCorrection = { enabled = "1", brightness = "1.00", contrast = "1.05", saturation = "1.15", gamma = "1.00", temperature = "0.00" },
        Sharpen         = { enabled = "1", amount = "0.35" },
        Vignette        = { enabled = "0", strength = "0.25", inner = "0.35" },
        LUT             = { enabled = "0", texture = "/sdcard/ReShade/luts/warm_tone.cube", strength = "1.00" },
        Deband          = { enabled = "1", strength = "0.40" },
    }
end

local function serialize(tbl)
    local lines = {}
    for section, kv in pairs(tbl) do
        table.insert(lines, string.format("[%s]", section))
        for k, v in pairs(kv) do
            table.insert(lines, string.format("%s=%s", k, tostring(v)))
        end
    end
    return table.concat(lines, "\n") .. "\n"
end

function M.apply()
    M.value = readCurrent()
    plugin.file.write(M.cfgPath, serialize(M.value))
    print("[postfx] wrote " .. M.cfgPath)
end

function M.set(section, key, value)
    local base = readCurrent()
    if not base[section] then base[section] = {} end
    base[section][key] = tostring(value)
    plugin.file.write(M.cfgPath, serialize(base))
    print(string.format("[postfx] %s.%s = %s", section, key, tostring(value)))
end

function M.toggle(section, on)
    M.set(section, "enabled", on and "1" or "0")
end

function M.get()
    local base = readCurrent()
    for section, kv in pairs(base) do
        for k, v in pairs(kv) do print(string.format("%s.%s = %s", section, k, v)) end
    end
end

-- console commands
plugin.register_command("postfx_apply", function() M.apply() end)
plugin.register_command("postfx_get",   function() M.get()   end)
plugin.register_command("postfx_set",   function(cmd) local a, b, c = cmd:match("^set (%S+) (%S+) (%S+)$"); if a then M.set(a, b, c) end end)
plugin.register_command("postfx_on",    function(cmd) local s = cmd:match("^on (%S+)$"); if s then M.toggle(s, true) end end)
plugin.register_command("postfx_off",   function(cmd) local s = cmd:match("^off (%S+)$"); if s then M.toggle(s, false) end end)

print("[postfx] loaded. commands: postfx_get / postfx_set <Sect> <key> <val> / postfx_on|off <Sect>")
return M