-- SPDX-License-Identifier: MIT
local function remember(kind, message)
    return kind .. "/" .. message
end

local function check(kind, message, last)
    return last ~= nil and last ~= (kind .. "/" .. message)
end

return "watch_record", remember, "watch_changed", check
