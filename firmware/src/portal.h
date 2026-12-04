// WLAN-Einrichtung ueber einen eigenen Accesspoint mit Weboberflaeche.
//
// Ohne gespeicherte Zugangsdaten -- oder wenn die Verbindung nicht zustande
// kommt -- macht das Geraet ein eigenes Netz auf ("Buddy-XXXX") und beantwortet
// jede Adresse mit dem Einrichtungsformular. Danach bleibt der Webserver auch
// im normalen Betrieb erreichbar, damit sich das Netz spaeter wechseln laesst.
#pragma once

#include <Arduino.h>
#include <Preferences.h>

namespace portal {

// Wird gerufen, wenn jemand /notify aufruft -- etwa eine Automation in
// Home Assistant, wenn es an der Tuer klingelt.
typedef void (*NotifyFn)(const char* id, const char* title,
                         uint32_t secs, uint8_t kind, bool clear);
void setNotifyHandler(NotifyFn fn);

void begin(Preferences* prefs);   // laedt Zugangsdaten, startet STA oder AP
void loop();                      // Webserver und DNS bedienen
void forgetAndOpenAp();           // Zugangsdaten verwerfen, Accesspoint oeffnen

bool apActive();                  // Einrichtungsnetz offen?
bool connected();                 // mit einem WLAN verbunden?
bool connecting();                // Verbindungsversuch laeuft
const char* apSsid();
const char* apPass();
String address();                 // IP im jeweils aktiven Modus
String staSsid();                 // Name des gespeicherten Netzes

}  // namespace portal
