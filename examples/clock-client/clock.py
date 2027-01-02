"""Local CYD client, Python 3.9+. No third-party dependencies."""
import argparse
import http.client
import json
import os
import sys
import zlib
from pathlib import Path
from urllib.parse import urlencode, urlsplit


class Clock:
    def __init__(self, host, code="", token=""):
        url = urlsplit(host if "://" in host else "http://" + host)
        if (url.scheme != "http" or not url.hostname or url.username is not None
                or url.path not in ("", "/") or url.query or url.fragment):
            raise ValueError("Set CLOCK_HOST to the clock IP or hostname")
        self.host, self.port = url.hostname, url.port or 80
        self.code, self.token = code, token

    def request(self, path, payload=None, *, form=False):
        headers = {}
        if path in ("/api/notify", "/api/notify/verify") and self.token:
            headers["X-Notify-Token"] = self.token
        elif self.code:
            headers["X-Clock-Code"] = self.code
        else:
            raise ValueError("Set CLOCK_CODE from Settings > Weather")
        body = None
        if isinstance(payload, bytes):
            body = payload
            headers.update({"Content-Type": "application/octet-stream",
                            "X-Gif-Length": str(len(body)),
                            "X-Gif-CRC": f"{zlib.crc32(body):08x}"})
        elif form:
            body = urlencode(payload).encode()
            headers["Content-Type"] = "application/x-www-form-urlencoded"
        elif payload is not None:
            body = json.dumps(payload, ensure_ascii=False).encode()
            headers["Content-Type"] = "application/json"
        conn = http.client.HTTPConnection(self.host, self.port, timeout=20)
        try:
            conn.request("GET" if body is None else "POST", path, body, headers)
            response = conn.getresponse()
            text = response.read().decode("utf-8", "replace")
            if not 200 <= response.status < 300:
                raise ValueError(f"HTTP {response.status} {text}")
            return json.loads(text) if response.headers.get_content_type() == "application/json" else text
        finally:
            conn.close()

    def list_items(self, resource):
        data = self.request("/api/" + resource)
        rows = data["events"] if resource == "events" else data
        return [row for row in rows if row["version"] != "0"]

    def save(self, resource, **fields):
        return self.request("/api/" + resource, fields)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="cmd", required=True)
    commands.add_parser("state")
    commands.add_parser("notify").add_argument("message")
    commands.add_parser("gif").add_argument("file", type=Path)
    commands.add_parser("sound").add_argument("index", type=int)
    commands.add_parser("cities").add_argument("country", type=int)
    weather = commands.add_parser("weather")
    for name in ("temp", "wind", "press"):
        weather.add_argument("--" + name, type=int, choices=[0, 1], required=True)
    weather.add_argument("--location", type=int, nargs=2, metavar=("COUNTRY", "CITY"))
    for resource in ("todos", "events"):
        actions = commands.add_parser(resource).add_subparsers(dest="op", required=True)
        actions.add_parser("list")
        for op in ("create", "update", "delete"):
            action = actions.add_parser(op)
            if op != "create":
                action.add_argument("slot", type=int)
                action.add_argument("version", help="Latest version from list or save")
            if op == "delete":
                continue
            if resource == "todos":
                action.add_argument("--text", required=op == "create")
                action.add_argument("--done", action=argparse.BooleanOptionalAction)
            else:
                action.add_argument("--title", required=op == "create")
                action.add_argument("--date", required=op == "create", metavar="YYYY-MM-DD")
                action.add_argument("--time", metavar="HH:MM")
                action.add_argument("--show-on-clock", dest="showOnClock",
                                    action=argparse.BooleanOptionalAction)
    args = vars(parser.parse_args())
    cmd = args.pop("cmd")
    client = Clock(os.getenv("CLOCK_HOST", ""), os.getenv("CLOCK_CODE"), os.getenv("CLOCK_TOKEN"))
    if cmd in ("todos", "events"):
        if args["op"] == "list":
            result = client.list_items(cmd)
        else:
            result = client.save(cmd, **{k: v for k, v in args.items() if v is not None})
    elif cmd == "notify":
        result = client.request("/api/notify", args)
    elif cmd == "gif":
        file = args["file"]
        if not 14 <= file.stat().st_size <= 32752:
            raise ValueError("GIF must be 14 to 32752 bytes")
        result = client.request("/gif", file.read_bytes())
    elif cmd == "sound":
        result = client.request("/alarm-sound", {"sound": args["index"]}, form=True)
    elif cmd == "cities":
        result = client.request("/cities?" + urlencode(args))
    elif cmd == "weather":
        location = args.pop("location")
        if location:
            args["country"], args["city"] = location
        result = client.request("/weather", args, form=True)
    else:
        result = client.request("/state")
    print(result if isinstance(result, str) else json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, http.client.HTTPException) as error:
        sys.exit(str(error))
