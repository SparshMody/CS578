"""Run with python3 server.py, then open http://localhost:8000."""
import argparse
import csv
import json
import math
import os
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

HERE = os.path.dirname(os.path.abspath(__file__))
DASHBOARD = os.path.join(HERE, "dashboard.html")
READINGS_CSV = os.path.join(HERE, "logs", "readings.csv")
OBSERVATIONS_CSV = os.path.join(HERE, "..", "testing", "observations.csv")
FIELDS = ["server_time", "bin_id", "location", "seq", "uptime_ms", "distance_cm",
          "raw_median_cm", "fill_pct", "level", "empty_cm", "full_cm",
          "valid_ratio", "rssi", "client_ip"]
STALE_SECONDS = 20
OBSERVATION_FIELDS = ["server_time", "bin_id", "trial", "arrangement", "true_level",
                      "true_fill_pct", "reported_level", "reported_fill_pct",
                      "distance_cm", "valid_ratio", "rssi", "notes"]
latest = {}
history = {}
lock = threading.Lock()


def save_csv(path, fields, reading):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    write_header = not os.path.exists(path) or os.path.getsize(path) == 0
    with open(path, "a", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=fields, extrasaction="ignore")
        if write_header:
            writer.writeheader()
        writer.writerow(reading)


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def send_data(self, status, data, content_type="application/json"):
        if not isinstance(data, bytes):
            data = json.dumps(data).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        url = urlparse(self.path)
        if url.path in ("/", "/index.html"):
            with open(DASHBOARD, "rb") as file:
                self.send_data(200, file.read(), "text/html; charset=utf-8")
        elif url.path == "/api/bins":
            now = time.time()
            bins = []
            with lock:
                for bin_id in sorted(latest):
                    reading = dict(latest[bin_id])
                    age = now - reading["server_time"]
                    reading["age_s"] = round(age, 1)
                    reading["stale"] = age > STALE_SECONDS
                    reading["last_update_iso"] = time.strftime(
                        "%Y-%m-%d %H:%M:%S", time.localtime(reading["server_time"]))
                    reading["missed_packets"] = "not tracked"
                    bins.append(reading)
            self.send_data(200, {"server_time": now, "stale_after_s": STALE_SECONDS, "bins": bins})
        elif url.path == "/api/history":
            query = parse_qs(url.query)
            bin_id = query.get("bin_id", [""])[0]
            try:
                count = max(0, min(600, int(query.get("n", ["120"])[0])))
            except ValueError:
                return self.send_data(400, {"error": "n must be an integer"})
            with lock:
                points = history.get(bin_id, [])[-count:] if count else []
            self.send_data(200, {"bin_id": bin_id, "points": points})
        else:
            self.send_data(404, {"error": "not found"})

    def do_POST(self):
        route = urlparse(self.path).path
        if route not in ("/api/update", "/api/test_sample"):
            return self.send_data(404, {"error": "This endpoint is not available in the simplified server."})
        try:
            length = int(self.headers.get("Content-Length", 0))
            if length < 0:
                raise ValueError
            reading = json.loads(self.rfile.read(length))
        except (ValueError, UnicodeDecodeError):
            return self.send_data(400, {"error": "invalid JSON"})
        if not isinstance(reading, dict) or not isinstance(reading.get("bin_id"), str):
            return self.send_data(400, {"error": "bin_id must be a nonempty string"})
        bin_id = reading["bin_id"].strip()
        if not bin_id:
            return self.send_data(400, {"error": "bin_id must be a nonempty string"})
        if route == "/api/test_sample":
            reference = reading.get("true_fill_pct", "")
            if reference not in ("", None):
                try:
                    reference = float(reference)
                    if not 0 <= reference <= 100:
                        raise ValueError
                except (ValueError, TypeError):
                    return self.send_data(400, {"error": "reference fill must be 0-100 or blank"})
            if reading.get("true_level", "") not in ("", "25%", "50%", "75%", "Full"):
                return self.send_data(400, {"error": "invalid reference level"})
            with lock:
                current = latest.get(bin_id)
                if current is None:
                    return self.send_data(404, {"error": "no reading from the device yet"})
                if time.time() - current["server_time"] > STALE_SECONDS:
                    return self.send_data(409, {"error": "reading is stale; restore live data first"})
                sample = {"server_time": time.strftime("%Y-%m-%d %H:%M:%S"), "bin_id": bin_id,
                          "trial": reading.get("trial", ""), "arrangement": reading.get("arrangement", ""),
                          "true_level": reading.get("true_level", ""), "true_fill_pct": reference,
                          "reported_level": current["level"], "reported_fill_pct": current["fill_pct"],
                          "distance_cm": current["distance_cm"], "valid_ratio": current.get("valid_ratio"),
                          "rssi": current.get("rssi"), "notes": reading.get("notes", "")}
                save_csv(OBSERVATIONS_CSV, OBSERVATION_FIELDS, sample)
            return self.send_data(200, {"ok": True, "recorded": sample})
        for field in ("distance_cm", "fill_pct"):
            value = reading.get(field)
            if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
                return self.send_data(400, {"error": field + " must be a finite number"})
        if reading["distance_cm"] <= 0 or not 0 <= reading["fill_pct"] <= 100:
            return self.send_data(400, {"error": "distance must be positive and fill must be 0-100"})
        if reading.get("level") not in ("25%", "50%", "75%", "Full"):
            return self.send_data(400, {"error": "invalid level"})
        reading["bin_id"] = bin_id
        reading["server_time"] = time.time()
        reading["client_ip"] = self.client_address[0]
        with lock:
            save_csv(READINGS_CSV, FIELDS, reading)
            latest[bin_id] = reading
            points = history.setdefault(bin_id, [])
            points.append({"t": reading["server_time"], "fill_pct": reading["fill_pct"],
                           "distance_cm": reading["distance_cm"], "level": reading["level"]})
            history[bin_id] = points[-600:]
        print(bin_id, reading["level"], "distance:", reading["distance_cm"], "cm")
        self.send_data(200, {"ok": True})


def main():
    global STALE_SECONDS
    parser = argparse.ArgumentParser(description="Smart Trash Bin dashboard server")
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8000)
    parser.add_argument("--stale", type=int, default=20)
    args = parser.parse_args()
    STALE_SECONDS = args.stale
    server = ThreadingHTTPServer((args.host, args.port), Handler)
    print(f"Dashboard: http://localhost:{args.port}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("Server stopped.")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
