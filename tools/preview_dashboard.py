"""Serve the firmware's web pages with sample data on localhost."""

import argparse
import json
import math
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import time
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]


def embedded(path, delimiter):
    return (ROOT / path).read_text(encoding="utf-8").split(
        f'R"{delimiter}(', 1)[1].split(f'){delimiter}"', 1)[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    now = int(time.time() // 60 * 60)
    marker = now - 22 * 60
    points = []
    for minute in range(60):
        co2 = (610 + 17 * minute if minute < 37 else
               585 + 655 * math.exp(-(minute - 37) / 9))
        points.append((now - (59 - minute) * 60,
                       round(co2 + 12 * math.sin(minute * 1.6)),
                       round(26.0 + .65 * math.sin(minute / 16) - .6 * (minute >= 37), 1),
                       round(51.0 + 1.2 * math.sin(minute / 13) + 2.2 * (minute >= 37), 1)))
    csv = "time,co2_avg,co2_peak,temp,rh,samples,event\n"
    csv += "".join(f"{t},{co2},{co2 + 15},{temp},{rh},12,\n" for t, co2, temp, rh in points)
    csv += f"{marker},,,,,0,window_opened\n"
    _, co2, temp, rh = points[-1]
    sample = dict(co2=co2, temperature=temp, humidity=rh, age=2)
    summary = dict(sample=sample, time=now, storage=True, windowAt=marker,
                   windowOpen=True, samples=720, uptime=3600, heap=190000)

    pages = {
        "/": ("text/html", embedded("src/postcard_server.cpp", "HTML")),
        "/air": ("text/html", embedded("include/air_page.h", "AIR")),
        "/update": ("text/html", embedded("src/postcard_server.cpp", "OTA")),
        "/setup": ("text/html", embedded("src/wifi_setup.cpp", "SET")),
    }

    class Preview(BaseHTTPRequestHandler):
        def do_GET(self):
            path = urlsplit(self.path).path
            routes = {
                **pages,
                "/oomi-app.css": ("text/css", embedded("include/app_shell.h", "CSS")),
                "/oomi-mark.svg": ("image/svg+xml", (ROOT / "docs/previews/oomi-single-o.svg").read_text()),
                "/api/air/now": ("application/json", json.dumps(summary)),
                "/api/air/room": ("text/plain", "Studio"),
                "/api/status": ("application/json", '{"mode":"oomi","playing":false}'),
                "/api/air/history": ("text/csv", csv),
                "/api/air/export.csv": ("text/csv", csv),
                "/api/wifi/current": ("text/plain", "Studio Wi-Fi"),
                "/api/release": ("text/plain", "Oomi is up to date."),
                "/api/release/installed": ("text/plain", "11"),
                "/setup/networks": ("application/json", '["Studio Wi-Fi","Guest Wi-Fi"]'),
            }
            if path not in routes:
                self.send_error(404)
                return
            content_type, body = routes[path]
            data = body.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", content_type + "; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            if path == "/api/release":
                self.send_header("X-Oomi-Release", "11")
            self.end_headers()
            self.wfile.write(data)

    with ThreadingHTTPServer(("127.0.0.1", args.port), Preview) as server:
        print(f"Sample-data preview: http://127.0.0.1:{args.port}/air", flush=True)
        server.serve_forever()


if __name__ == "__main__":
    main()
