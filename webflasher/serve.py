#!/usr/bin/env python3
"""Lokaler Testserver fuer den Flasher.

Gegenueber `python3 -m http.server` mit einem wichtigen Unterschied: jede
Antwort traegt `Cache-Control: no-store`. Sonst haelt der Browser ein altes
manifest.json fest, und der Installer bietet eine Version an, die laengst
ersetzt ist -- ein Fehler, der sich nur schwer erkennen laesst.

Web Serial braucht einen sicheren Kontext: localhost zaehlt als sicher,
eine LAN-IP nicht. Zum Teilen im Netz braucht es HTTPS.
"""
import http.server
import os
import socket
import sys


class NoCache(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store, must-revalidate")
        self.send_header("Pragma", "no-cache")
        self.send_header("Expires", "0")
        super().end_headers()

    def log_message(self, fmt, *args):      # knapper als das Standardformat
        sys.stderr.write("  %s\n" % (fmt % args))


def free_port(start):
    for port in range(start, start + 20):
        with socket.socket() as s:
            if s.connect_ex(("127.0.0.1", port)) != 0:
                return port
        print(f"Port {port} ist belegt, versuche den naechsten ...")
    return start


def main():
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    port = free_port(int(sys.argv[1]) if len(sys.argv) > 1 else 8123)

    version = "unbekannt"
    try:
        import json
        version = json.load(open("manifest.json"))["version"]
    except Exception:
        pass

    print()
    print(f"  http://localhost:{port}   <- in Chrome oder Edge oeffnen")
    print(f"  manifest.json meldet Version {version}")
    print("  Beenden mit Strg+C")
    print()
    http.server.HTTPServer(("127.0.0.1", port), NoCache).serve_forever()


if __name__ == "__main__":
    main()
