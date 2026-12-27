-- SPDX-License-Identifier: MIT
if fleet:test(rules.trigger) then
    fleet:run(rules.effect)
end
