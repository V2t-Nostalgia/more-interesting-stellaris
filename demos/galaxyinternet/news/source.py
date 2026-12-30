# SPDX-License-Identifier: MIT
import re

def facts(box, country):
    # The file name is the complete message. Numeric order is event order.
    if country is None:
        return
    for path in sorted(box.glob(f"gi-{country}-*.fact")):
        match = re.fullmatch(r"gi-([0-9]+)-([0-9]+)-(\w+)\.fact", path.name)
        if not match or int(match[1]) != country:
            continue
        value = match[3]
        if value == 'declared':
            source, kind = 'on_war_beginning', 'war'
        elif value in ('cautious','proactive','attack_allowed'):
            source, kind = 'on_policy_changed', 'first_contact_protocol'
        else:
            continue
        path.unlink()
        yield dict(id=int(match[2]), country=country, source=source, kind=kind, value=value)
