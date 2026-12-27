-- SPDX-License-Identifier: MIT
return function(fleet, rules)
    if fleet:test(rules.eligible) and false then
        fleet:run(rules.grant)
    end
end
