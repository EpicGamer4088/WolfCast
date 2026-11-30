# WolfCast

![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-blue)

WolfCast ist eine kleine Omarchy-App, die den Linux-Bildschirm über Chromecast
an einen WolfVision Cynap sendet. Die Windows-EXE `vSolutionCast.exe` verwendet laut
WolfVision ein eigenes, nicht dokumentiertes Übertragungsprotokoll. WolfCast
verwendet deshalb **Chromecast**. AirPlay ist als alternative Option vorhanden;
der Cynap Pure Mini lehnte bei einem konkreten Test jedoch dessen Kopplung ab.
Funktionen wie Windows-Treiber, virtueller Zweitmonitor, Touchback und proprietäre
vSolution-Cast-Steuerbefehle sind hier nicht implementiert.

Ein Cynap Pure Mini wurde über TCP erreicht und seine Chromecast-
Geräteidentität mit Googles Cast-Zertifikatskette erfolgreich geprüft. Die
lokale Wayland-Aufnahme lieferte nach der Portal-Korrektur Videobilder. Die
tatsächliche Bildübertragung muss vor Ort mit sichtbarem Bildschirm geprüft werden.
Chromecast muss auf der betreffenden Cynap-Netzwerkschnittstelle aktiv sein.
Rechner und Cynap müssen über LAN oder WLAN erreichbar sein.

## Installation

Im Projektordner:

```sh
./bin/install-user
```

Damit sind App und die Übertragungssender im Benutzerkonto installiert.
Für Omarchy startet man **WolfCast** danach über `Super + Space`. Der Sender
benötigt GStreamer-Plugins und PipeWire. Falls die unten genannten Checks
fehlschlagen, fehlen Systempakete; installiere sie einmalig mit:

```sh
sudo pacman -S --needed gstreamer gst-plugins-base gst-plugins-good \
  gst-plugins-bad gst-plugins-ugly gst-plugin-pipewire \
  xdg-desktop-portal xdg-desktop-portal-hyprland avahi \
  protobuf openssl opus ffmpeg pipewire libpulse
```

Alternative als Arch-Paket: `./bin/install`. Das Paket enthält App und beide
Sender und zieht die Laufzeitpakete nach. Es erfordert sudo für die
Paketinstallation. Das fertige Paket in `release/` lässt sich auf einem
anderen aktuellen Omarchy/Arch-System mit `sudo pacman -U ./wolfcast-*.pkg.tar.zst`
installieren (bei mehreren Versionen eine konkrete Paketdatei auswählen); auf älteren Systemständen können Bibliotheksversionen abweichen.

## Benutzung

1. Mit dem Netzwerk des Cynap verbinden und **Chromecast** auswählen.
2. **Geräte suchen** drücken oder die IP-Adresse vom Cynap-Bildschirm eingeben.
3. **Bildschirm übertragen** drücken und bei Bedarf den Bildschirm im lokalen
   Wayland-Freigabedialog auswählen. Wenn die Freigabe gespeichert wurde,
   erscheint kein Dialog. Mit **Übertragung stoppen** beenden.

Der Dialog gehört zum Linux-Rechner, nicht zum Cynap. Der angezeigte Cynap-PIN
gehört zu anderen Verbindungswegen und wird bei Chromecast nicht abgefragt.

Die PIN von Windows+K gehört zum Miracast-Verbindungsweg. Je nach Cynap-
Konfiguration kann AirPlay eine eigene PIN verlangen. [WolfVision weist darauf
hin, dass Chromecast am Pure Mini keine PIN unterstützt](https://info.wolfvision.com/quickstart/cynap-pure-mini/).
Wenn die Schule eine PIN für jeden Verbindungsweg verlangt, muss AirPlay oder
ein anderer PIN-fähiger Weg funktionieren; Chromecast erfüllt diese Vorgabe nicht.

| Taste | Aktion |
| --- | --- |
| Leertaste | Start/Stopp |
| `?` | Hilfe |
| `Q` | Beenden |

## Diagnose

In der App **Diagnose anzeigen** öffnen. Für die lokale Prüfung:

```sh
gst-inspect-1.0 pipewiresrc
gst-inspect-1.0 nvh264enc  # NVIDIA, sonst z. B. x264enc
doubletake-wolfcast -version
```

Die Gerätesuche nutzt zuerst mDNS und fragt danach das begrenzte /24-Netz der
eingegebenen oder zuletzt verwendeten IP direkt ab. Ohne bekannte Empfänger-IP
verwendet sie das lokale Netz. Bei einem Empfänger hinter einem Router muss
dessen IP beim ersten Mal manuell eingegeben werden; danach ist sein Netz für
die Suche gespeichert.
Die Namen stammen aus der Cast-Geräteinformation (`/setup/eureka_info`).
Bei einem fehlenden GStreamer-Encoder die Paketinstallation oben ausführen.
Ein erreichbares, aber nicht verbundenes Gerät kann auf deaktiviertes AirPlay,
eine andere PIN, eine Firewall oder ein anderes Netzwerk hinweisen.

Wenn **Systemton übertragen** aktiviert ist, erzwingt WolfCast Audio im Sender
und lässt die lokale Ausgabe eingeschaltet. Die Monitoraufnahme enthält aber
Stille, wenn die lokale Standardausgabe stumm oder auf 0 % gestellt ist; WolfCast
zeigt diesen Zustand während der Übertragung an. Für Ton muss die lokale
Standardausgabe aktiv sein.

## Drittkomponenten

`vendor/castmirror/castmirror` wurde aus
[CastMirror linux-v1.0.4](https://github.com/vindeckyy/CastMirror/releases/tag/linux-v1.0.4)
gebaut. `vendor/castmirror/cynap-compat.patch` korrigiert die
Cast-Authentifizierung für ältere Geräte, die keinen Nonce-Echo-Wert senden,
und die Wayland-Bildschirmaufnahme über `OpenPipeWireRemote`. Die Portal-Sitzung
bleibt während der Aufnahme offen. Zertifikatskette und Signatur über das
TLS-Gerätezertifikat bleiben geprüft. Upstream-Commit und Patch liegen in
`vendor/castmirror/`. Lizenz: Apache-2.0.

`vendor/doubletake.tar.gz` ist die unveränderte Linux-Version v0.7.0 von
[omarroth/doubletake](https://github.com/omarroth/doubletake/releases/tag/v0.7.0).
SHA-256: `c637d16828455a211469114de3aebc0c32d0740038f765348f8123102d4d49bc`.
Der installierte Sender `doubletake-wolfcast` wurde aus dem
Quellcode mit `vendor/doubletake-cynap-pairing.patch` neu gebaut. Der Patch
probiert bei einem vom Empfänger beworbenen älteren AirPlay-Kopplungsweg nach
einem leeren HTTP-500-Fehler auch das ursprüngliche Binärformat. Ob der Cynap
dieses akzeptiert, ist noch nicht am Gerät bestätigt. Upstream-Commit steht in
`vendor/doubletake-upstream-commit.txt`. Doubletake ist LGPL-3.0-or-later mit
beigefügten GPL-Lizenzteilen; siehe `vendor/extracted/usr/share/licenses/doubletake/`.
Die vollständigen modifizierten Quellstände und Bauhinweise für beide Sender
liegen unter [vendor/sources](vendor/sources/README.md).

WolfVision-Dokumente: [Protokoll und PIN](https://wolfvision.com/media/986/download/security-white-paper-cynap-systems.pdf?v=8),
[Chromecast unter Linux und AirPlay am Cynap](https://wolfvision.com/wolf/Cynap-Core-PRO_Quick-Start-Guide.pdf).

## Lizenz

Required Notice: Copyright 2026 Tim Platzer

Der eigenentwickelte WolfCast-Code steht unter der **PolyForm Noncommercial License 1.0.0**. WolfCast ist ein Source-Available-Projekt mit öffentlich einsehbarem Quellcode, aber kein Open-Source-Projekt im Sinne der OSI-Definition.

Die eigene Anwendung darf im Rahmen der Lizenz kostenlos für zulässige private, schulische und sonstige nichtkommerzielle Zwecke verwendet und verändert werden. Die Weiterverbreitung richtet sich nach dem vollständigen Lizenztext. Kommerzielle Nutzung außerhalb der dort ausdrücklich zulässigen Zwecke erfordert eine gesonderte Genehmigung des Rechteinhabers. Anfragen können über das [GitHub-Profil](https://github.com/EpicGamer4088) gestellt werden.

Maßgeblich ist der englische Lizenztext in [LICENSE](LICENSE). Die Zuordnung der Lizenzen und Hinweise zu Drittkomponenten stehen in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) und [NOTICE](NOTICE). Drittanbieterkomponenten behalten ihre eigenen Lizenzbedingungen; die PolyForm-Beschränkungen gelten nicht für diese Komponenten.

WolfCast ist ein unabhängiges, inoffizielles Projekt und steht in keiner offiziellen Verbindung zu WolfVision, Google oder dem Omarchy-Projekt. Die genannten Produktnamen dienen der Beschreibung der Kompatibilität. Haftung und Gewährleistung richten sich nach den jeweiligen Lizenzbedingungen und zwingendem Recht.
