# Thitronik WiPro III safe.lock / ESPHome – RX-Diagnose v0.1

**Status: Entwicklungsprototyp, ausschließlich lesend.** Keine Sendeleitung, keine Schaltausgänge, keine Lock-Entität, keine Steuerbefehle und keine Rohtelegramm-Ausgabe. Nicht als Einbruchschutz, zuverlässige Verriegelungsanzeige oder Auslöser automatischer Aktionen verwenden. Es wurde kein Test an einer realen WiPro durchgeführt. Die im bisherigen Projekt genannte Multimeteranzeige unter 3 V belegt weder Spitzenpegel noch Anschlussbelegung.

## Ausgangsbasis

Connection Node 2.3.3 (`505e7f45d3c81bb21c203692c751f6f2a050e29466a18f36653eafbd922ba6a2`), Brain ESP-NOW 2.3.3 (`130b133db06aa8ed73943bfe5192e890948756930bfcbf0a9e86590d61b8498d`), App 1.2.14. Die Zuordnungen sind statische Kandidaten aus der bisherigen Analyse; die physische Polarität und die Modellkompatibilität sind nicht bestätigt.

Für diesen Stand wurden 209 Instruktionsstellen der Connection Node und 101 der Brain-ESP-NOW-Firmware aus vorhandenen Disassemblierungen mit den Original-Image-Bytes abgeglichen, ohne Abweichung. Das ist keine unabhängige Neudekodierung aller Instruktionen. Relevante Stellen: Connection Node 0x42018FF8, 0x42019098, 0x42011C1D–0x42011CBB, 0x4201C944, 0x4202032C, 0x42072DE8; Brain 0x4201A009, 0x4201A0A6, 0x420368FC.

## Installation / Prüfung

1. ZIP in einen eigenen Ordner entpacken; der Ordner `components` muss neben `thitronik.yaml` liegen.
2. `secrets.example.yaml` nach `secrets.yaml` kopieren. Eigene WLAN-Daten, einen gültigen Base64-Schlüssel für ESPHome Native API (32 zufällige Bytes) und ein starkes OTA-Passwort einsetzen. Keine Geheimnisse im Chat teilen.
3. In einer Umgebung mit ESPHome zunächst `esphome config thitronik.yaml`, anschließend `esphome compile thitronik.yaml` ausführen. Das Projekt wurde hier nicht mit der vollständigen ESPHome-/ESP-IDF-Toolchain kompiliert. Eventuelle Buildfehler bitte mit Log melden, ohne Zugangsdaten.
4. Zunächst ohne Verbindung zur Alarmanlage auf dem Dev Kit per USB testen (optional `esphome run thitronik.yaml`). Die Zustände müssen ohne Eingangssignal als nicht aktuell erscheinen.
5. Vor einem realen Anschluss muss der Ausgang der WiPro, sein Massebezug und der maximale Signalpegel mit geeigneter Messtechnik oder gesicherten Anschlussdaten bestätigt werden. Ein Multimeter reicht dafür nicht. Geeigneter hochohmiger, ggf. gepufferter Eingangsanschluss; Versorgung nicht über die Signalleitung. Nicht an Fahrzeug-12-V-Leitungen anschließen. GPIO34 ist beim klassischen ESP32 ein reiner Eingang; keine TX-Verbindung zur WiPro herstellen. Die Auswahl von GPIO34 ist eine Entwurfsentscheidung, nicht eine rekonstruierte Revotion-Pinbelegung. Bei ungeklärtem Pegel keine direkte Verbindung herstellen.

## Architektur und Grenzen

Die Komponente verwendet einen GPIO-Flankeninterrupt mit Zeitstempeln und einen Puffer. Anders als Revotion verwendet dieser Prototyp kein RMT; das ermöglicht ein portables, getrennt testbares Empfangsmodell für den klassischen ESP32. Die GPIO-Interrupt- und WLAN-Laufzeitverträglichkeit wurde nicht gemessen. Die Firmwareanalyse stützt das rekonstruierte Empfangsformat. Bei Symbolfehler, Pufferverlust oder ungültiger Struktur verwirft der Prototyp bewusst die Aktualitätsfreigabe. Nach fünf Sekunden ohne akzeptierten Rahmen sind Statuswerte als nicht aktuell zu behandeln. Die Text-/Zahlensensoren aktualisieren periodisch; deshalb kann die Darstellung in Home Assistant gegenüber der internen Prüfung verzögert sein.

Eine Strukturprüfung ist keine Integritäts- oder Authentizitätsgarantie. Selbst ein als aktuell angezeigter Rahmen belegt nicht den tatsächlichen Fahrzeugzustand. Die numerischen Werte bleiben als Kandidaten gekennzeichnet. Die Listen `stat` und `bat` werden ohne fachliche Polaritätsinterpretation dargestellt. Keine Zuordnung der Listenpositionen zu bestimmten Fenstern, Türen oder Batteriewarnungen. Es wird kein `lock`-Steuerobjekt bereitgestellt. Keine Befehle zur Verriegelung oder Entriegelung implementiert.

## Offline-Test

`g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/test_rx.cpp -o test_rx && ./test_rx`

Die 3339 synthetischen Testfälle prüfen den isolierten C++-Empfangskern: gültige und ungültige Symbolabschlüsse, Rahmenerkennung, Strukturfehler, Aktualitätsgrenze, Rekonstruktion sämtlicher Bytewerte an einem Testfeld, Unabhängigkeit der sechs binären Kandidaten. Sie belegen weder ein korrektes elektrisches Signal noch die tatsächliche fachliche Zuordnung an der WiPro und auch nicht die ESPHome-Integration. Kein Hardware-I/O in den Tests.

## Referenzen zur ESPHome-Schnittstelle

- https://esphome.io/components/external_components/
- https://api-docs.esphome.io/classesphome_1_1_internal_g_p_i_o_pin.html
- https://esphome.io/components/esp32/

