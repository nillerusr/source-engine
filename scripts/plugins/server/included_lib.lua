-- included_lib.lua
-- Minimal library file included by lua_seng_compat_test.lua via include().

seng_lib_shared_value = (seng_lib_shared_value or 0) + 1

function seng_lib_hello()
    return "hello from included_lib (count=" .. tostring(seng_lib_shared_value) .. ")"
end