// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/expression.hpp>
namespace mis::dynamic {
// Host only. Port owns the active frame, declared names and permission checks.
// enter must use a prebound native selector, invoke visit synchronously exactly
// once on a match and never substitute the caller on a miss.
template<class Port, class Consumer>
bool visit(Port& port, Text object, Consumer&& consume) {
    const auto e=parse(object);
    if ((e.kind!=Kind::current && e.kind!=Kind::target) || !port.active()) return false;
    bool called=false, accepted=false;
    const bool ok=port.enter(e,[&](auto& subject) {
        if (called) { accepted=false; return; }
        called=true;
        if (port.active() && port.live(subject))
            accepted=consume(subject) && port.active() && port.live(subject);
    });
    return ok && called && accepted && port.active();
}

template<class Port, class Subject>
std::optional<double> number(Port& port, Subject& subject, Text value) {
    auto e=parse(value);
    if (e.kind!=Kind::variable || !port.active() || !port.live(subject)) return {};
    auto n=port.lookup(subject,e.name);
    if (!n || !std::isfinite(*n) || !port.active() || !port.live(subject)) return {};
    return *n;
}
}
