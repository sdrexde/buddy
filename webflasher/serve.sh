#!/usr/bin/env bash
# Lokaler Testserver. Siehe serve.py -- der sperrt zusaetzlich den Cache,
# damit der Browser kein altes manifest.json festhaelt.
cd "$(dirname "$0")"
exec python3 serve.py "$@"
