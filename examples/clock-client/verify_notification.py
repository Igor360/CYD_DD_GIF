"""Run on the same LAN as the clock. Requires Python 3.8+."""
import json
import os
import secrets
import sys
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.request import Request, urlopen

class Receiver(BaseHTTPRequestHandler):
    def do_POST(self):
        self.connection.settimeout(3)
        try:
            n = int(self.headers.get("Content-Length", "0"))
            if not 0 < n <= 512 or self.path != "/clock/answer":
                return self.send_error(400)
            data = json.loads(self.rfile.read(n))
            if (not isinstance(data, dict) or data.get("id") != self.server.request_id
                    or data.get("receipt") != self.server.receipt
                    or data.get("action") not in ("confirm", "decline")
                    or time.monotonic() >= self.server.deadline):
                return self.send_error(403)
        except (ValueError, TimeoutError):
            return self.send_error(400)
        self.server.action = data["action"]
        self.send_response(204)
        self.end_headers()

def main():
    with HTTPServer(("0.0.0.0", 8080), Receiver) as server:
        server.request_id = secrets.token_hex(12)
        body = dict(id=server.request_id, title="Home automation",
                    message="Turn on the porch lights?", duration=60,
                    callback_port=server.server_port, callback_path="/clock/answer")
        request = Request("http://" + sys.argv[1] + "/api/notify/verify",
                          data=json.dumps(body).encode(),
                          headers={"Content-Type": "application/json",
                                   "X-Notify-Token": os.environ["CLOCK_TOKEN"]})
        with urlopen(request, timeout=10) as response:
            server.receipt = json.load(response)["receipt"]
        server.deadline = time.monotonic() + 90
        server.action = None
        server.timeout = 1
        print("Waiting for a tap on the clock...", flush=True)
        while server.action is None and time.monotonic() < server.deadline:
            server.handle_request()
        print(server.action or "No verified response")
        return 0 if server.action == "confirm" else 1

if __name__ == "__main__":
    sys.exit(main())
