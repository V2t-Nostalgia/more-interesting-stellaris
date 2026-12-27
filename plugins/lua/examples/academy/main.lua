-- SPDX-License-Identifier: MIT
return {
    action = "academy_train",
    trigger = "academy_can_train",
    effect = "academy_lesson",
    execute = function(fleet, rules)
        if fleet:test(rules.trigger) then
            fleet:run(rules.effect)
        end
    end
}
