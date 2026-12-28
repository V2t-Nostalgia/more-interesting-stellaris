# SPDX-License-Identifier: MIT
"""Local camera authoring. Start this file as a stdio MCP server."""
import json
import os
import re
import sys
from pathlib import Path
from typing import Literal
from mcp.server.fastmcp import FastMCP
from pydantic import BaseModel, ConfigDict, Field

# Resolve the single sibling project module even when launched from another cwd.
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from movie_project import export_for_mcp, make_project, preview

server = FastMCP("Cinematography")
stream = None


class Shot(BaseModel):
    """Eye relative to anchor, gaze at target. Angles in radians."""
    model_config = ConfigDict(extra="forbid", allow_inf_nan=False)
    anchor: str
    target: str
    distance: float = Field(gt=0)
    yaw: float
    pitch: float
    seconds: float = Field(gt=0)
    transition: Literal["arc", "cut"] | None = None
    yaw_space: Literal["anchor"] | None = None
    anchor_x: float | None = None
    anchor_y: float | None = None
    anchor_z: float | None = None
    target_x: float | None = None
    target_y: float | None = None
    target_z: float | None = None


def call(op, **payload):
    global stream
    if stream is None:
        token = os.environ["MIS_LENS"]
        if not re.fullmatch("[a-f0-9]{32}", token):
            raise ValueError("Invalid session key")
        stream = open(r"\\.\pipe\mis-lens-" + token[:16], "r+b", buffering=0)
    try:
        data = memoryview((json.dumps(dict(op=op, session=os.environ["MIS_LENS"][16:], **payload), allow_nan=False) + "\n").encode())
        while data:
            n = stream.write(data)
            if not n:
                raise ConnectionError("Pipe closed")
            data = data[n:]
        buf = bytearray()
        while not buf.endswith(b"\n"):
            piece = stream.read(65536)
            if not piece:
                raise ConnectionError("Session ended. List the scene again.")
            buf.extend(piece)
        result = json.loads(buf)
    except BaseException:
        stream.close()
        stream = None
        raise
    if "error" in result:
        raise ValueError(result)
    return result


@server.tool()
def scene_list() -> dict:
    """Discover current-system references and live XYZ positions. Refresh after scene changes."""
    return call("list")


@server.tool()
def camera_read() -> dict:
    """Read the native eye, target, distance and angles, playback time and zero-based segment."""
    return call("read")


def bind(shots, bindings):
    request = preview(make_project([shot.model_dump(exclude_unset=True) for shot in shots]), bindings)
    for row in request["shots"]:
        for field in ("anchor", "target"):
            row[field] = request["bindings"][row[field]]
        yield row


@server.tool()
def sequence_preview(bindings: dict[str, str], shots: list[Shot], replace: str | None = None) -> dict:
    """Bind roles to scene refs. Cut holds, arc moves to the key. Supply your take to replace."""
    return call("replace" if replace else "preview", take=replace, shots=list(bind(shots, bindings)))


@server.tool()
def sequence_control(take: str, action: Literal["stop", "replay"]) -> dict:
    """Release to the previous view or restart the same work with live positions."""
    return call(action, take=take)


@server.tool()
def sequence_export(bindings: dict[str, str], shots: list[dict]) -> dict:
    """Pass original project shots and scope/selected/event_target bindings to the project exporter."""
    return export_for_mcp(bindings, shots)


if __name__ == "__main__":
    server.run(transport="stdio")
