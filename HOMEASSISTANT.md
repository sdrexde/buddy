# Buddy in Home Assistant

Der Buddy nimmt Meldungen über seinen eigenen Webserver entgegen. Kein Broker,
kein Polling, keine zusätzliche Integration — Home Assistant ruft einfach eine
Adresse auf.

```text
http://192.168.11.18/notify?title=Es+klingelt&kind=bell&secs=20
```

| Parameter | Bedeutung | Vorgabe |
| --- | --- | --- |
| `id` | Kürzel der Meldung. Gleiches Kürzel ersetzt, statt zu stapeln | `meldung` |
| `title` | Text unter dem Symbol | `Meldung` |
| `kind` | Symbol, siehe Liste unten | `bell` |
| `secs` | Dauer in Sekunden. **`0` = bleibt stehen** | `20` |
| `clear` | `1` zieht die Meldung mit diesem `id` zurück | — |
| `preset` | Vorlage vom Gerät statt einzelner Parameter | — |
| `key` | nur nötig, wenn ein Schlüssel gesetzt ist | — |

Bis zu **vier Meldungen gleichzeitig**. Stehen mehrere an, wechselt die
Anzeige alle vier Sekunden; Punkte unten zeigen, wie viele es sind. Ein Tipper
stellt alle für 30 Sekunden zurück — er löscht sie nicht, denn eine Tür, die
offen steht, soll wieder auffallen.

## Symbole

| `kind` | | `kind` | | `kind` | |
| --- | --- | --- | --- | --- | --- |
| `bell` | Klingel | `window` | Fenster offen | `car` | Auto |
| `door` | Tür offen | `mail` | Post | `bulb` | Licht |
| `gate` | Gartentor offen | `drop` | Wasser | `trash` | Müll |
| `garage` | Garage offen | `lock` | Abgeschlossen | `info` | Hinweis |
| `washer` | Waschmaschine | `person` | Bewegung | `warn` | Achtung |

## Am Gerät einstellen

Im Browser unter `http://192.168.11.18/meldungen` lassen sich bis zu sechs
**Vorlagen** anlegen: Kürzel, Text, Symbol, Dauer. Jede Zeile hat einen Knopf
*Auf dem Gerät zeigen* — damit siehst du das Symbol direkt auf dem Display,
statt es dir vorzustellen.

Home Assistant ruft dann nur noch das Kürzel auf:

```text
http://192.168.11.18/notify?preset=garage
http://192.168.11.18/notify?preset=garage&clear=1
```

Text, Symbol und Dauer ändern sich damit am Gerät, ohne dass eine Automation
angefasst werden muss.

Die Adresse funktioniert mit GET und POST. Zum Ausprobieren reicht der
Browser oder:

```bash
curl 'http://192.168.11.18/notify?title=Test&secs=10'
```

Die IP dieses Geräts ist **192.168.11.18**. Sie steht auch am Gerät in der
Ansicht **NETZ**. Damit sie fest bleibt, im Router eine feste Zuordnung für
die MAC-Adresse des Buddy eintragen — ändert sie sich, zeigen alle
Automationen ins Leere.

## 1. rest_command anlegen

In `configuration.yaml`, IP anpassen:

```yaml
rest_command:
  buddy_meldung:
    url: >-
      http://192.168.11.18/notify?id={{ kuerzel | default('meldung') }}&title={{ titel | urlencode }}&kind={{ art | default('bell') }}&secs={{ dauer | default(20) }}
    method: get
    timeout: 5
  buddy_zurueck:
    url: "http://192.168.11.18/notify?id={{ kuerzel }}&clear=1"
    method: get
    timeout: 5
```

Beide gehören unter **einen** `rest_command:`-Schlüssel. Steht der Schlüssel
zweimal in der Datei, nimmt Home Assistant nur den letzten.

Danach Home Assistant neu laden (Entwicklerwerkzeuge → YAML → Neu laden).

## 2. An die Klingel-Automation hängen

Als zusätzliche Aktion in der bestehenden Automation:

```yaml
  - action: rest_command.buddy_meldung
    continue_on_error: true
    data:
      kuerzel: klingel
      titel: Es klingelt
      art: bell
      dauer: 20
```

`continue_on_error: true` ist wichtig: Ist der Buddy aus oder nicht erreichbar,
läuft der Rest der Automation trotzdem durch — Durchsagen, Telegram und der
Kamera-Schnappschuss dürfen nicht an einem Tischgerät hängen.

## Zustände: setzen und zurückziehen

Für Türen und Tore sind zwei Aktionen nötig — eine beim Öffnen, eine beim
Schließen. Mit `secs: 0` bleibt die Meldung stehen, solange sie gilt:

```yaml
alias: Garage offen
triggers:
  - trigger: state
    entity_id: binary_sensor.garage
    to: "on"
actions:
  - action: rest_command.buddy_meldung
    continue_on_error: true
    data:
      kuerzel: garage
      titel: Garage offen
      art: garage
      dauer: 0
```

```yaml
alias: Garage wieder zu
triggers:
  - trigger: state
    entity_id: binary_sensor.garage
    to: "off"
actions:
  - action: rest_command.buddy_zurueck
    continue_on_error: true
    data:
      kuerzel: garage
```

`buddy_zurueck` ist der zweite Befehl aus dem Block oben.

## Weitere Verwendung

Die Adresse ist bewusst allgemein gehalten, die Klingel ist nur ein Fall:

```yaml
  - action: rest_command.buddy_meldung
    continue_on_error: true
    data:
      kuerzel: wasch
      titel: Waschmaschine fertig
      art: washer
      dauer: 60
```

```yaml
  - action: rest_command.buddy_meldung
    continue_on_error: true
    data:
      kuerzel: fenster
      titel: Fenster offen
      art: window
      dauer: 0
```

## Fertige Vorlagen

Unter `http://192.168.11.18/meldungen` eintragen:

| Kürzel | Text | Symbol | Sekunden |
| --- | --- | --- | --- |
| `klingel` | Es klingelt | `bell` | 20 |
| `haustuer` | Eingangstür offen | `door` | 0 |
| `gartentor` | Gartentür offen | `gate` | 0 |
| `garage` | Garage offen | `garage` | 0 |
| `wasch` | Waschmaschine fertig | `washer` | 60 |

`0` heißt: bleibt stehen, bis Home Assistant sie zurückzieht. Die drei
Türzustände brauchen deshalb je zwei Automationen, die Klingel und die
Waschmaschine nur eine.

Aufruf aus Home Assistant:

```text
http://192.168.11.18/notify?preset=haustuer
http://192.168.11.18/notify?preset=haustuer&clear=1
```

## Vorher im Simulator testen

Der Simulator versteht dieselbe Adresse. Auf dem Pi:

```bash
python3 buddy.py --notify-port 8080
```

Dann in Home Assistant die IP des Pi mit `:8080` eintragen. So lässt sich die
Automation prüfen, bevor die Hardware drankommt. Mit der Taste `B` geht der
Simulator alle Symbole der Reihe nach durch.

## Zugriff beschränken

Ohne Schlüssel kann jeder im Netz Meldungen schicken. Das ist im Heimnetz
meist in Ordnung. Wer es enger haben will, setzt in den Preferences des
Geräts einen Wert unter `nkey`; dann muss jeder Aufruf `&key=...` mitführen.
