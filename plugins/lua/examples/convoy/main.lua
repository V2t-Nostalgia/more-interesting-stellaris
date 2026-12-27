-- SPDX-License-Identifier: MIT
return function(fleet, rules)
    if fleet:test(rules.eligible) then
        fleet:run(rules.grant)
    end
end
