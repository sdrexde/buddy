#include "portal.h"

#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>

#include "icons.h"

namespace portal {
namespace {

Preferences* P = nullptr;
WebServer    server(80);
DNSServer    dns;

char apName[20] = "Buddy";
char apKey[16]  = "";
bool apOn       = false;
bool serverOn   = false;

NotifyFn onNotify = nullptr;

String  pendingSsid, pendingPass;
bool    tryPending = false;
uint32_t tryStart  = 0;

constexpr uint32_t kConnectMs = 15000;   // so lange auf das WLAN warten

// --- Seite ------------------------------------------------------------------
// Bewusst eine einzige kleine Datei ohne externe Abhaengigkeiten: das Geraet
// hat im Einrichtungsnetz keinen Internetzugang, es kann also nichts nachladen.
const char kCss[] PROGMEM =
    "<style>"
    ":root{color-scheme:dark}"
    "body{margin:0;background:#131210;color:#f2eee8;"
    "font:16px/1.55 system-ui,-apple-system,'Segoe UI',sans-serif}"
    "main{max-width:26rem;margin:0 auto;padding:2rem 1rem 3rem}"
    "h1{font-size:1.6rem;margin:0 0 .2rem}"
    "p.sub{color:#a09789;margin:0 0 1.8rem;font-size:.95rem}"
    "label{display:block;margin:0 0 1.1rem;font-size:.9rem;color:#a09789}"
    "select,input{display:block;width:100%;box-sizing:border-box;margin-top:.35rem;"
    "padding:.7rem;border-radius:8px;border:1px solid #312d27;"
    "background:#1c1a17;color:#f2eee8;font-size:1rem}"
    "button{width:100%;padding:.9rem;border:0;border-radius:8px;cursor:pointer;"
    "background:#f5a524;color:#1c1408;font-weight:600;font-size:1rem}"
    "small{color:#a09789;display:block;margin-top:1.6rem;font-size:.82rem}"
    ".box{background:#1c1a17;border:1px solid #312d27;border-radius:10px;"
    "padding:.9rem 1rem;margin-bottom:1.4rem;font-size:.92rem}"
    "</style>";

String escape(const String& in) {
  String out;
  for (char c : in) {
    if (c == '&')      out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else               out += c;
  }
  return out;
}

void sendForm(const String& note) {
  const int n = WiFi.scanNetworks();          // dauert ein paar Sekunden
  String p;
  p.reserve(3000);
  p += F("<!doctype html><html lang=de><head><meta charset=utf-8>"
         "<meta name=viewport content='width=device-width,initial-scale=1'>"
         "<title>Buddy WLAN</title>");
  p += FPSTR(kCss);
  p += F("</head><body><main><h1>Buddy</h1>"
         "<p class=sub>WLAN einrichten</p>");
  if (note.length()) p += "<div class=box>" + escape(note) + "</div>";

  p += F("<form method=post action=/save>"
         "<label>Netz<select name=ssid>");
  if (n <= 0) {
    p += F("<option value=''>kein Netz gefunden</option>");
  } else {
    for (int i = 0; i < n && i < 20; ++i) {
      const String s = WiFi.SSID(i);
      if (!s.length()) continue;
      p += "<option value='" + escape(s) + "'>" + escape(s) + "  ("
           + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
  }
  p += F("</select></label>"
         "<label>oder Name von Hand<input name=ssid2 autocomplete=off "
         "placeholder='nur nötig bei verstecktem Netz'></label>"
         "<label>Passwort<input name=pass type=password "
         "autocomplete=current-password></label>"
         "<button type=submit>Verbinden</button></form>");
  p += F("<p style='margin-top:1.6rem'><a href='/meldungen'>Meldungen "
         "einstellen</a></p>");
  p += F("<small>Das Gerät startet nach dem Speichern neu und verbindet sich. "
         "Klappt das nicht, öffnet es dieses Netz wieder.</small>"
         "</main></body></html>");
  WiFi.scanDelete();
  server.send(200, "text/html; charset=utf-8", p);
}

void handleRoot()  { sendForm(""); }

// --- Meldungen einstellen ---------------------------------------------------
//
// Bis zu sechs Vorlagen, gespeichert als eine Zeichenkette in den
// Preferences: je Zeile  kuerzel|titel|symbol|sekunden.
// Home Assistant ruft dann nur noch /notify?preset=kuerzel auf -- Titel,
// Symbol und Dauer stehen am Geraet und lassen sich dort aendern, ohne die
// Automation anzufassen.
constexpr uint8_t kMaxPresets = 6;

struct Preset {
  String id, title, kind;
  uint32_t secs;
};

uint8_t loadPresets(Preset* out) {
  const String raw = P->getString("presets", "");
  uint8_t n = 0;
  int pos = 0;
  while (n < kMaxPresets && pos < (int)raw.length()) {
    int nl = raw.indexOf('\n', pos);
    if (nl < 0) nl = raw.length();
    String row = raw.substring(pos, nl);
    pos = nl + 1;
    if (!row.length()) continue;
    int a = row.indexOf('|'), b = row.indexOf('|', a + 1),
        c = row.indexOf('|', b + 1);
    if (a < 0 || b < 0 || c < 0) continue;
    out[n].id    = row.substring(0, a);
    out[n].title = row.substring(a + 1, b);
    out[n].kind  = row.substring(b + 1, c);
    out[n].secs  = row.substring(c + 1).toInt();
    ++n;
  }
  return n;
}

void sendPresets(const String& note) {
  Preset ps[kMaxPresets];
  const uint8_t n = loadPresets(ps);

  String p;
  p.reserve(6000);
  p += F("<!doctype html><html lang=de><head><meta charset=utf-8>"
         "<meta name=viewport content='width=device-width,initial-scale=1'>"
         "<title>Buddy Meldungen</title>");
  p += FPSTR(kCss);
  p += F("<style>table{width:100%;border-collapse:collapse;font-size:.9rem}"
         "td{padding:.2rem .25rem}input,select{margin-top:0}"
         "input.s{text-align:right}button.t{background:#312d27;color:#f2eee8;"
         "padding:.5rem .6rem;font-weight:400}</style>");
  p += F("</head><body><main><h1>Meldungen</h1>"
         "<p class=sub>Vorlagen für Home Assistant</p>");
  if (note.length()) p += "<div class=box>" + escape(note) + "</div>";

  p += F("<form method=post action=/meldungen><table>");
  for (uint8_t i = 0; i < kMaxPresets; ++i) {
    const String ix = String(i);
    p += "<tr><td><input name=i" + ix + " placeholder='Kürzel' value='"
         + escape(i < n ? ps[i].id : String()) + "'></td>";
    p += "<td><input name=t" + ix + " placeholder='Text' value='"
         + escape(i < n ? ps[i].title : String()) + "'></td></tr>";
    p += "<tr><td><select name=k" + ix + ">";
    for (uint8_t k = 0; k < IC_COUNT; ++k) {
      const bool sel = (i < n && ps[i].kind == kIconNames[k]);
      p += String("<option value='") + kIconNames[k] + "'"
           + (sel ? " selected" : "") + ">" + kIconLabels[k] + "</option>";
    }
    p += "</select></td><td><input class=s name=s" + ix
         + " inputmode=numeric placeholder='Sekunden, 0 = bleibt' value='"
         + (i < n ? String(ps[i].secs) : String()) + "'>"
         + "</td></tr><tr><td colspan=2 style='padding-bottom:.9rem'>"
         + "<button type=button class=t onclick=\"zeig(" + ix + ")\">"
         + "Auf dem Gerät zeigen</button></td></tr>";
  }
  p += F("</table><button type=submit>Speichern</button></form>");

  p += F("<h2 style='font-size:1rem;margin:2rem 0 .6rem'>Aufruf</h2>"
         "<div class=box style='font-family:ui-monospace,monospace;"
         "font-size:.82rem;word-break:break-all'>"
         "/notify?preset=<i>kürzel</i><br>"
         "/notify?preset=<i>kürzel</i>&amp;clear=1</div>"
         "<small>Die zweite Form zieht eine stehende Meldung zurück — "
         "etwa wenn die Tür wieder zu ist. Ohne Vorlage geht auch "
         "/notify?id=…&amp;title=…&amp;kind=…&amp;secs=…</small>");

  p += F("<script>function zeig(i){var f=document.forms[0];"
         "var q='/notify?id=vorschau&title='+encodeURIComponent(f['t'+i].value||'Test')"
         "+'&kind='+f['k'+i].value+'&secs=6';fetch(q);}</script>");
  p += F("<p style='margin-top:1.8rem'><a href='/'>Zurück zur "
         "WLAN-Einrichtung</a></p></main></body></html>");
  server.send(200, "text/html; charset=utf-8", p);
}

void handlePresetsGet() { sendPresets(""); }

void handlePresetsSave() {
  String raw;
  uint8_t n = 0;
  for (uint8_t i = 0; i < kMaxPresets; ++i) {
    const String ix = String(i);
    String id = server.arg("i" + ix);
    id.trim();
    if (!id.length()) continue;
    String title = server.arg("t" + ix);
    title.trim();
    if (!title.length()) title = id;
    String kind = server.arg("k" + ix);
    if (!kind.length()) kind = "info";
    uint32_t secs = server.arg("s" + ix).toInt();
    raw += id + "|" + title + "|" + kind + "|" + String(secs) + "\n";
    ++n;
  }
  P->putString("presets", raw);
  sendPresets(String(n) + " Vorlagen gespeichert.");
}

void handleSave() {
  String ssid = server.arg("ssid2");
  if (!ssid.length()) ssid = server.arg("ssid");
  const String pass = server.arg("pass");

  if (!ssid.length()) {
    sendForm("Bitte ein Netz auswählen oder den Namen eintragen.");
    return;
  }
  P->putString("wssid", ssid);
  P->putString("wpass", pass);

  String p;
  p += F("<!doctype html><html lang=de><head><meta charset=utf-8>"
         "<meta name=viewport content='width=device-width,initial-scale=1'>"
         "<title>Buddy WLAN</title>");
  p += FPSTR(kCss);
  p += F("</head><body><main><h1>Gespeichert</h1><p class=sub>");
  p += escape(ssid);
  p += F("</p><div class=box>Das Gerät verbindet sich jetzt. Das Display zeigt, "
         "ob es geklappt hat, und nennt die neue Adresse.</div>"
         "<small>Dieses Einrichtungsnetz wird gleich geschlossen.</small>"
         "</main></body></html>");
  server.send(200, "text/html; charset=utf-8", p);

  pendingSsid = ssid;
  pendingPass = pass;
  tryPending  = true;
}

// --- Meldung von aussen ----------------------------------------------------
// GET oder POST /notify?title=Es+klingelt&kind=bell&secs=20[&key=...]
//
// Bewusst eine einzige Adresse mit Klartext-Parametern: so laesst sie sich
// aus Home Assistant mit einem rest_command aufrufen, aus einem Browser
// testen und mit curl pruefen, ohne dass ein Broker dazwischen muss.
void handleNotify() {
  const String nkey = P->getString("nkey", "");
  if (nkey.length() && server.arg("key") != nkey) {
    server.send(403, "text/plain", "falscher Schlüssel\n");
    return;
  }
  const bool clear = server.arg("clear") == "1";

  // Vorlage? Dann Titel, Symbol und Dauer von dort, Parameter duerfen
  // einzeln ueberschreiben.
  String id = server.arg("id");
  String title = server.arg("title");
  String kindArg = server.arg("kind");
  bool haveSecs = server.hasArg("secs");
  uint32_t secs = haveSecs ? (uint32_t)server.arg("secs").toInt() : 20;

  const String preset = server.arg("preset");
  if (preset.length()) {
    Preset ps[kMaxPresets];
    const uint8_t n = loadPresets(ps);
    bool found = false;
    for (uint8_t i = 0; i < n; ++i)
      if (ps[i].id == preset) {
        if (!id.length())      id = ps[i].id;
        if (!title.length())   title = ps[i].title;
        if (!kindArg.length()) kindArg = ps[i].kind;
        if (!haveSecs)         secs = ps[i].secs;
        found = true;
        break;
      }
    if (!found) {
      server.send(404, "text/plain", "Vorlage unbekannt\n");
      return;
    }
  }
  if (!id.length()) id = "meldung";
  if (!title.length()) title = "Meldung";

  // secs = 0 ist kein Fehler, sondern "bleibt stehen" -- fuer Tuerzustaende.
  if (secs > 3600) secs = 3600;
  if (!kindArg.length()) kindArg = "bell";
  const uint8_t kind = iconByName(kindArg.c_str());

  Serial.printf("/notify %s: %s (%s, %us%s)\n", id.c_str(), title.c_str(),
                kindArg.c_str(), secs, clear ? ", zurueckgezogen" : "");
  if (onNotify) onNotify(id.c_str(), title.c_str(), secs, kind, clear);
  server.send(200, "text/plain", "ok\n");
}

void handleNotFound() {       // alles auf das Formular lenken (Captive Portal)
  if (apOn) {
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "nicht gefunden");
  }
}

void startServer() {
  if (serverOn) return;
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/meldungen", HTTP_GET, handlePresetsGet);
  server.on("/meldungen", HTTP_POST, handlePresetsSave);
  server.on("/notify", HTTP_GET, handleNotify);
  server.on("/notify", HTTP_POST, handleNotify);
  server.onNotFound(handleNotFound);
  server.begin();
  serverOn = true;
}

void makeApName() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(apName, sizeof(apName), "Buddy-%02X%02X", mac[4], mac[5]);
  // Passwort bleibt gleich, damit es auf dem Display verlaesslich stimmt.
  String saved = P->getString("appw", "");
  if (saved.length() >= 8) {
    strncpy(apKey, saved.c_str(), sizeof(apKey) - 1);
  } else {
    snprintf(apKey, sizeof(apKey), "buddy%02X%02X", mac[3], mac[4]);
    P->putString("appw", apKey);
  }
}

void openAp() {
  WiFi.mode(WIFI_AP_STA);                 // STA bleibt an, sonst kein Scan
  WiFi.softAP(apName, apKey);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  apOn = true;
  startServer();
  Serial.printf("Accesspoint %s / %s -> http://%s\n", apName, apKey,
                WiFi.softAPIP().toString().c_str());
}

void closeAp() {
  if (!apOn) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
  Serial.println("Accesspoint geschlossen");
}

void startSta(const String& ssid, const String& pass) {
  WiFi.begin(ssid.c_str(), pass.c_str());
  tryStart = millis();
  Serial.printf("verbinde mit %s ...\n", ssid.c_str());
}

}  // namespace

// ---------------------------------------------------------------------------
void setNotifyHandler(NotifyFn fn) { onNotify = fn; }

void begin(Preferences* prefs) {
  P = prefs;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  makeApName();

  const String ssid = P->getString("wssid", "");
  if (ssid.length()) {
    startSta(ssid, P->getString("wpass", ""));
  } else {
    openAp();
  }
}

void loop() {
  if (apOn) dns.processNextRequest();
  if (serverOn) server.handleClient();

  // Nach dem Speichern: Accesspoint schliessen und das neue Netz probieren.
  if (tryPending) {
    tryPending = false;
    closeAp();
    startSta(pendingSsid, pendingPass);
  }

  // Verbindungsversuch ueberwachen.
  if (tryStart && WiFi.status() == WL_CONNECTED) {
    tryStart = 0;
    startServer();                 // auch im Heimnetz erreichbar bleiben
    Serial.printf("verbunden, IP %s\n", WiFi.localIP().toString().c_str());
  } else if (tryStart && millis() - tryStart > kConnectMs) {
    tryStart = 0;
    Serial.println("Verbindung fehlgeschlagen -> Accesspoint");
    openAp();
  }
}

void forgetAndOpenAp() {
  P->remove("wssid");
  P->remove("wpass");
  WiFi.disconnect(false, true);
  tryStart = 0;
  openAp();
}

bool apActive()   { return apOn; }
bool connected()  { return WiFi.status() == WL_CONNECTED; }
bool connecting() { return tryStart != 0; }
const char* apSsid() { return apName; }
const char* apPass() { return apKey; }

String address() {
  if (connected()) return WiFi.localIP().toString();
  if (apOn)        return WiFi.softAPIP().toString();
  return String("--");
}

String staSsid() { return P ? P->getString("wssid", "") : String(); }

}  // namespace portal
