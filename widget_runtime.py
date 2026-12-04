"""Deklarative Widgets: eine JSON-Datei pro Widget, kein Code noetig.

Ein Widget beschreibt nur *was* angezeigt wird. Optional holt es Daten per
HTTPS und zieht Werte mit einem Mini-Pfad ($.a.b[0].c) heraus. Genau dieses
Format kann spaeter auch die Firmware parsen (ArduinoJson) -- erst wenn das
nicht mehr reicht, lohnt sich ein Lua-Interpreter auf dem Geraet.
"""
import json
import os
import threading
import time
import urllib.request

TIMEOUT = 6


def resolve(path, data):
    """'$.current.temperature_2m' oder '$.hits[0].title' aufloesen."""
    if not isinstance(path, str) or not path.startswith("$"):
        return path
    cur = data
    for part in path[1:].lstrip(".").split("."):
        if not part:
            continue
        name, _, idx = part.partition("[")
        if name:
            if not isinstance(cur, dict) or name not in cur:
                return None
            cur = cur[name]
        while idx:
            i, _, idx = idx.partition("]")
            try:
                cur = cur[int(i)]
            except (ValueError, IndexError, TypeError, KeyError):
                return None
            idx = idx.lstrip("[")
    return cur


class Widget:
    def __init__(self, spec):
        self.spec = spec
        self.name = spec.get("name", spec.get("id", "Widget"))
        self.rows = spec.get("rows", [])
        self.refresh = float(spec.get("refresh_s", 600))
        self.data = spec.get("data")          # Demo-Daten, falls offline
        self.error = None
        self._fetched = 0.0
        self._busy = False

    @property
    def url(self):
        return (self.spec.get("source") or {}).get("url")

    def tick(self):
        if not self.url or self._busy:
            return
        if self.data is not None and self._fetched == 0 and self.spec.get("prefer_demo"):
            return
        if time.time() - self._fetched < self.refresh:
            return
        self._busy = True
        threading.Thread(target=self._fetch, daemon=True).start()

    def _fetch(self):
        try:
            req = urllib.request.Request(self.url, headers={"User-Agent": "buddy/0.1"})
            with urllib.request.urlopen(req, timeout=TIMEOUT) as r:
                self.data = json.loads(r.read().decode("utf-8", "replace"))
            self.error = None
        except Exception as e:                # offline ist ein normaler Zustand
            self.error = type(e).__name__
        finally:
            self._fetched = time.time()
            self._busy = False

    def value(self, row):
        v = resolve(row.get("value"), self.data) if self.data is not None else None
        if v is None:
            return row.get("fallback", "--")
        if isinstance(v, float):
            v = round(v, int(row.get("digits", 1)))
        return v


def load(folder):
    out = []
    for fn in sorted(os.listdir(folder)):
        if fn.endswith(".json"):
            with open(os.path.join(folder, fn), encoding="utf-8") as f:
                out.append(Widget(json.load(f)))
    return out
