# SPDX-License-Identifier: MIT
"""Portable storyboards. Scene handles only enter preview(), never the document."""
from copy import deepcopy
from decimal import Decimal
import json
import math
import os
from pathlib import Path
import re
import struct
import tempfile

ENDS = ("anchor", "target")
NUMBERS = ("distance", "yaw", "pitch", "seconds")
AXES = tuple(f"{end}_{axis}" for end in ENDS for axis in "xyz")
FIELDS = ENDS + NUMBERS + AXES + ("transition", "yaw_space")
SCOPE = re.compile(r"event_target:[A-Za-z_][A-Za-z_0-9]*")


def number(value, double=False):
    if type(value) not in (int, float):
        return False
    try:
        if double:
            return math.isfinite(float(value))
        f = struct.unpack("f", struct.pack("f", value))[0]
        return math.isfinite(f) and (f != 0 or value == 0)
    except (OverflowError, struct.error):
        return False


def inspect_shots(shots, bindings=None, native=False):
    errors = []
    roles = {}
    if not isinstance(shots, list) or not shots:
        return [], [dict(shot=None, field="shots", role=None, message="expected a non-empty list")]
    for i, shot in enumerate(shots, 1):
        def error(field, message, role=None):
            errors.append(dict(shot=i, field=field, role=role, message=message))

        if not isinstance(shot, dict):
            error("shots", "expected an object")
            continue
        for key in shot:
            if key not in FIELDS:
                error(key, "unsupported shot field")
        for key in ENDS:
            role = shot.get(key)
            if not isinstance(role, str) or not role.isidentifier():
                error(key, "expected a role identifier")
                continue
            roles[role] = None
            if bindings is None and not native:
                continue
            ref = bindings.get(role) if isinstance(bindings, dict) else None
            if not isinstance(ref, str) or not ref.strip():
                error(key, "missing binding", role)
            elif native and ref not in ('selected', 'scope') and not SCOPE.fullmatch(ref):
                error(key, "bind a native event_target by name", role)
        for key in NUMBERS + AXES:
            if key in AXES and key not in shot:
                continue
            if not number(shot.get(key), key == 'seconds'):
                error(key, "expected a finite camera number")
            elif key in ("distance", "seconds") and shot[key] <= 0:
                error(key, "must be positive")
        if shot.get("transition", "arc") not in ("arc", "cut"):
            error("transition", "expected arc or cut")
        if shot.get("yaw_space", "anchor") != "anchor":
            error("yaw_space", "only anchor-relative yaw is explicit")
    return list(roles), errors


def make_project(shots):
    """Rebuild the cast after editing, deleting or adding shots."""
    roles, errors = inspect_shots(shots)
    if errors:
        raise ValueError(errors)
    return dict(version=1, roles=roles, shots=deepcopy(shots))


def checked(project):
    if (not isinstance(project, dict) or set(project) != {"version", "roles", "shots"}
            or type(project["version"]) is not int or project["version"] != 1):
        raise ValueError("expected version 1, roles and shots only")
    clean = make_project(project["shots"])
    roles = project["roles"]
    if (not isinstance(roles, list)
            or not all(isinstance(x, str) for x in roles)
            or sorted(roles) != sorted(clean["roles"])):
        raise ValueError("roles must name the shot subjects exactly once")
    clean["roles"] = roles.copy()
    return clean


def save_project(path, project):
    data = json.dumps(checked(project), ensure_ascii=False, indent=2, allow_nan=False)
    tmp = tempfile.NamedTemporaryFile(dir=Path(path).parent, delete=False)
    try:
        with tmp:
            tmp.write((data + "\n").encode("utf8"))
        os.replace(tmp.name, path)
    finally:
        Path(tmp.name).unlink(missing_ok=True)


def load_project(path):
    def unique(pairs):
        obj = dict(pairs)
        if len(obj) != len(pairs):
            raise ValueError("duplicate JSON key")
        return obj
    return checked(json.loads(Path(path).read_bytes(), object_pairs_hook=unique))


def preview(project, bindings):
    """Bind an isolated request. The caller owns handle lifetimes."""
    doc = checked(project)
    _, errors = inspect_shots(doc["shots"], bindings or {})
    if errors:
        raise ValueError(errors)
    return dict(shots=doc["shots"], bindings={k: bindings[k] for k in doc["roles"]})


def sequence_export(shots, bindings):
    """Emit a PDX effect or all diagnostics. Shot numbers start at one."""
    roles, errors = inspect_shots(shots, bindings, native=True)
    if errors:
        return dict(script="", errors=errors)
    scopes = dict.fromkeys(bindings[r] for r in roles if SCOPE.fullmatch(bindings[r]))
    lines = []
    missing = []
    for i, shot in enumerate(shots, 1):
        lines.append(f"# {i} {shot['anchor']} -> {shot['target']}")
        sources = []
        for end in ENDS:
            role = shot[end]
            scope = bindings[role]
            if scope in scopes:
                missing.append((scope, i, end, role))
                lines.append(f"{scope} = {{ mis_camera_{end} = yes }}")
                scope = "saved"
            sources.append(f"{end} = {scope}")
        lines.extend(["mis_camera_shot = {", "    " + " ".join(sources)])
        for key in FIELDS[2:]:
            if key in shot:
                v = shot[key]
                token = v if isinstance(v, str) else format(Decimal(str(v)), "f")
                lines.append(f"    {key} = {token}")
        lines.append("}")
    if scopes:
        body = lines
        lines = ["if = {", "    limit = {"]
        lines.extend(f"        exists = {scope}" for scope in scopes)
        lines.append("    }")
        lines.extend("    " + line for line in body)
        lines.append("}")
        for scope, i, end, role in missing:
            lines.extend(["if = {", f"    limit = {{ NOT = {{ exists = {scope} }} }}",
                          f'    log = "Missing shot {i} {end} {role} {scope}"', "}"])
    return dict(script="\n".join(lines) + "\n", errors=[])


def export_for_mcp(bindings, shots):
    """Adapter for the cinematography server. No transport or scene access."""
    # The preview model declares optional axes. An omitted field is distinct
    # from an explicit null (invalid), or zero (an authored value).
    rows = [s.model_dump(exclude_unset=True) if hasattr(s, "model_dump") else s
            for s in shots] if isinstance(shots, list) else shots
    result = sequence_export(rows, bindings)
    if result["errors"]:
        raise ValueError(result["errors"])
    targets = {bindings[s[k]] for s in rows for k in ENDS}
    return dict(effect=result["script"], requires=sorted(t for t in targets if SCOPE.fullmatch(t)))
