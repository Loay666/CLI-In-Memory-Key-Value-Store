"""JSON Lines protocol shared by the Python GUI and the C CLI."""
from __future__ import annotations
import json
from typing import Any

PROTOCOL_VERSION = 1
SUPPORTED_COMMANDS = {"SET", "GET", "DELETE", "DEL", "EXISTS", "SIZE", "CLEAR", "KEYS", "DUMP", "HELP", "EXIT"}

class ProtocolError(ValueError):
    """Invalid local request or malformed response."""

def encode_request(command: str, **params: Any) -> str:
    command = command.strip().upper()
    if command not in SUPPORTED_COMMANDS:
        raise ProtocolError(f"Unsupported command: {command or '<empty>'}")
    request = {"version": PROTOCOL_VERSION, "command": command}
    if command in {"SET", "GET", "DELETE", "DEL", "EXISTS"}:
        key = params.get("key")
        if not isinstance(key, str) or not key:
            raise ProtocolError("key must be a non-empty string")
        request["key"] = key
    if command == "SET":
        value = params.get("value")
        if not isinstance(value, str):
            raise ProtocolError("value must be a string")
        request["value"] = value
    return json.dumps(request, ensure_ascii=False, separators=(",", ":"))

def decode_response(line: str) -> dict[str, Any]:
    try:
        response = json.loads(line)
    except (TypeError, json.JSONDecodeError) as exc:
        raise ProtocolError("C process returned invalid JSON") from exc
    if not isinstance(response, dict):
        raise ProtocolError("response must be a JSON object")
    if response.get("version") != PROTOCOL_VERSION:
        raise ProtocolError("unsupported or missing protocol version")
    if not isinstance(response.get("ok"), bool):
        raise ProtocolError("response must contain a boolean 'ok' field")
    return response
