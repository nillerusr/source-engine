-- ============================================================================
--  step_010.lua
--  Sets the physics simulation timestep to 0.1s via hook.
--  Install: copy to scripts/plugins/server/
-- ============================================================================

plugin.log("[step] loading, will set phys timestep to 0.1 on map start")

local applied = false

hook.Add("Think", "step_010_apply", function()
    if applied then return end
    applied = true

    local before = physenv.GetSimulationTimestep()
    physenv.SetSimulationTimestep(0.1)
    local after = physenv.GetSimulationTimestep()

    plugin.log("[step] timestep " .. tostring(before) .. " -> " .. tostring(after))
end)

plugin.on("level_shutdown", function()
    applied = false
end)