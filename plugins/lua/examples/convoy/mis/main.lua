-- SPDX-License-Identifier: MIT
return {
    action = "convoy_resupply",
    trigger = "convoy_eligible",
    effect = "convoy_grant",
    execute = function(fleet, rules)
        if fleet:test(rules.trigger) then
            fleet:run(rules.effect)
        end
    end
}
