# Drittanbieterkomponenten / Third-party notices

Die PolyForm Noncommercial License 1.0.0 gilt ausschließlich für eigene WolfCast-Bestandteile, nicht für Drittanbieter-Code oder dessen entsprechend lizenzierte Änderungen. Die ursprünglichen Copyright- und Lizenzhinweise bleiben maßgeblich.

## CastMirror

- Upstream: https://github.com/vindeckyy/CastMirror/releases/tag/linux-v1.0.4
- Lizenz: Apache-2.0
- Paketprogramm: `/usr/bin/castmirror-wolfcast` (aus dem Quellarchiv neu gebaut)
- Lizenz und Hinweise: `vendor/castmirror/LICENSE`, `vendor/castmirror/NOTICE`
- Änderungen: `vendor/castmirror/cynap-compat.patch` (Cast-Authentifizierung für ältere Empfänger und Wayland/PipeWire-Portalaufnahme). Eigene Änderungen an CastMirror werden unter Apache-2.0 bereitgestellt; bestehende Rechte Dritter bleiben unberührt.
- Vollständiger modifizierter Quellstand und Bauhinweise: `vendor/sources/castmirror-1.0.4-wolfcast-source.tar.gz` und `vendor/sources/README.md` ([öffentlich abrufbar](https://github.com/EpicGamer4088/WolfCast/tree/master/vendor/sources)).

## Doubletake

- Upstream: https://github.com/omarroth/doubletake
- Version: v0.7.0; dokumentierter Build-Commit: `3c768321b21e56b6a2581a498f1be56a98670e4d`
- Quellstand: https://github.com/omarroth/doubletake/tree/3c768321b21e56b6a2581a498f1be56a98670e4d
- Lizenz laut Projektdokumentation: LGPL-3.0-or-later, mit GPL-Lizenztext und ggf. separat lizenzierten Bestandteilen. Die ursprünglichen Dateihinweise sind maßgeblich.
- Lizenztexte: `vendor/extracted/usr/share/licenses/doubletake/LICENSE` und `COPYING.GPL` im selben Verzeichnis.
- Änderung: `vendor/doubletake-cynap-pairing.patch` (alternatives Binärformat bei älterem AirPlay-Kopplungsweg). Eigene Änderungen an Doubletake werden unter den jeweiligen ursprünglichen Lizenzbedingungen bereitgestellt.
- Vollständiger modifizierter Quellstand und Bauhinweise: `vendor/sources/doubletake-0.7.0-wolfcast-source.tar.gz` und `vendor/sources/README.md` ([öffentlich abrufbar](https://github.com/EpicGamer4088/WolfCast/tree/master/vendor/sources)).
- Die Sender werden als eigenständige ausführbare Programme über Kommandozeilenargumente gestartet. Die Lizenzbedingungen für Doubletake gewähren unabhängig von WolfCast die dort festgelegten Nutzungsrechte, auch kommerzielle Rechte.

Für die Weitergabe der modifizierten Binärdatei muss der vollständige zugehörige Quellcode einschließlich erforderlicher Build- und Installationsskripte gemäß den anwendbaren GNU-Lizenzbedingungen verfügbar sein. Die entsprechenden Quellarchive und Bauhinweise liegen im selben Repository unter `vendor/sources/`.

## Qt und Systemabhängigkeiten

WolfCast verwendet Qt 6 (Core, GUI, QML, Quick, Quick Controls 2, Network) sowie separat installierte Systemkomponenten, darunter GStreamer, PipeWire, Avahi und FFmpeg. Es gelten jeweils deren eigene Lizenzen. Qt-Lizenzinformationen: https://www.qt.io/licensing/open-source-lgpl-obligations . Die Rechte zur Änderung, zum Austausch und zum Debugging der LGPL-Komponenten bleiben unberührt. Für tatsächlich mitgelieferte Bibliotheken und eingebettete Abhängigkeiten gelten zusätzlich die jeweiligen Weitergabepflichten.

Lizenztexte und Hinweise in `vendor/` dürfen nicht durch die WolfCast-Lizenz ersetzt werden. Bei Widersprüchen hinsichtlich einer Drittkomponente gelten deren eigene Lizenzbedingungen.
