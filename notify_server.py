"""Nimmt /notify entgegen -- dieselbe Adresse wie auf dem Geraet.

Damit laesst sich die Home-Assistant-Automation gegen den Simulator testen,
bevor die Hardware drankommt:

    curl 'http://<pi>:8080/notify?title=Es+klingelt&kind=bell&secs=20'
"""
import http.server
import threading
import urllib.parse


def start(port, on_notify):
    class Handler(http.server.BaseHTTPRequestHandler):
        def _handle(self):
            u = urllib.parse.urlparse(self.path)
            if u.path != "/notify":
                self.send_error(404)
                return
            q = urllib.parse.parse_qs(u.query)
            title = q.get("title", ["Meldung"])[0]
            kind = q.get("kind", ["bell"])[0] or "bell"
            try:
                secs = max(1, min(300, int(q.get("secs", ["20"])[0])))
            except ValueError:
                secs = 20
            on_notify(q.get("id", ["meldung"])[0], title, secs, kind,
                      q.get("clear", ["0"])[0] == "1")
            self.send_response(200)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(b"ok\n")

        do_GET = do_POST = _handle

        def log_message(self, fmt, *args):
            pass

    srv = http.server.ThreadingHTTPServer(("0.0.0.0", port), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv
