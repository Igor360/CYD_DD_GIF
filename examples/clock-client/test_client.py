"""Offline smoke test using the real command line and a loopback HTTP server."""
import json
import os
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path


class Mock(BaseHTTPRequestHandler):
    def handle_request(self):
        body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        self.server.received = self.path, self.headers, body
        self.send_response(409 if b'"delete"' in body else 200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(b'[{"version":"0"},{"version":"1","slot":1}]' if self.command == "GET"
                         else b'{"slot":0,"version":"12"}')

    do_GET = do_POST = handle_request


def run(*args, status=0):
    env = dict(os.environ, CLOCK_HOST=f"127.0.0.1:{server.server_port}",
               CLOCK_CODE="01234567", CLOCK_TOKEN="test-token")
    proc = subprocess.run([sys.executable, str(Path(__file__).with_name("clock.py")), *args],
                          env=env, capture_output=True, text=True, timeout=6)
    assert proc.returncode == status, proc.stderr
    return proc


with HTTPServer(("127.0.0.1", 0), Mock) as server:
    threading.Thread(target=server.serve_forever, daemon=True).start()
    assert json.loads(run("todos", "list").stdout) == [{"version":"1","slot":1}]
    run("todos", "create", "--text", "Кава")
    path, headers, body = server.received
    assert path == "/api/todos" and headers["X-Clock-Code"] == "01234567"
    assert json.loads(body) == {"op":"create","text":"Кава"}
    run("events", "update", "1", "123", "--no-show-on-clock")
    assert server.received[0] == "/api/events"
    assert json.loads(server.received[2]) == dict(op="update", slot=1, version="123", showOnClock=False)
    assert "409" in run("todos", "delete", "0", "1", status=1).stderr
    run("notify", "Hello")
    assert server.received[1]["X-Notify-Token"] == "test-token"
    run("sound", "2")
    assert server.received[2] == b"sound=2"
    server.shutdown()
print("Client smoke tests passed")
