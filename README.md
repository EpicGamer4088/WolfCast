# WolfCast

![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-blue)

WolfCast spiegelt den Linux-Bildschirm mit optionalem Systemton über
Chromecast oder AirPlay. Als Ziele kommen WolfVision Cynap, Apple TV und
andere Empfänger infrage, die Bildschirmspiegelung über eines dieser
Protokolle anbieten. Die Kompatibilität hängt vom Empfänger und seiner
Firmware ab. Miracast wird derzeit nicht unterstützt.

Ein Cynap Pure Mini wurde über TCP erreicht und seine Chromecast-
Geräteidentität mit Googles Cast-Zertifikatskette erfolgreich geprüft. Die
lokale Wayland-Aufnahme lieferte nach der Portal-Korrektur Videobilder. Die
tatsächliche Bildübertragung muss vor Ort mit sichtbarem Bildschirm geprüft werden.
Chromecast muss auf der betreffenden Cynap-Netzwerkschnittstelle aktiv sein.
Rechner und Cynap müssen über LAN oder WLAN erreichbar sein.

Die Akzentfarbe folgt der lokalen Themendatei, falls vorhanden. Unter GNOME
übernimmt WolfCast die eingestellte Akzentfarbe und reagiert auf Änderungen.
Auf anderen Desktops verwendet es die Auswahlfarbe der Qt-Systempalette.

## Installation

Die Pakete enthalten WolfCast und beide für die jeweilige Distribution
gebauten Sender. Für Arch, Fedora 42 und Debian 13 liegen sie in `release/`.
Die Release-Dateinamen folgen `wolfcast_<Version>_<Architektur>_<Distribution>`
mit der jeweiligen Paketendung:

```sh
version=$(cat VERSION)
(cd release && sha256sum -c SHA256SUMS)
sudo pacman -U "./release/wolfcast_${version}-1_x86_64_arch.pkg.tar.zst"
sudo dnf install "./release/wolfcast_${version}-1_x86_64_fedora42.rpm"
sudo apt install "./release/wolfcast_${version}-1_amd64_debian13.deb"
```

Der jeweilige Befehl gilt nur auf der genannten Distribution. `./bin/install`
baut und installiert das Arch-Paket direkt auf Arch.
Der lokale Build aus denselben Quellen ist mit `./bin/install-user` möglich,
sofern die Entwicklungsbibliotheken installiert sind. Mit Podman oder Docker
erstellt `./bin/build-packages all` aus demselben Quellstand alle drei Pakete
und `release/SHA256SUMS`. Die ebenfalls erzeugte `release/INSTALLIEREN.txt`
ist eine kurze Anleitung zum Prüfen und Installieren der Pakete. Einzelne
Ziele sind `arch`, `fedora` und `debian`.
Auf Arch wird das Arch-Paket nativ gegen die lokalen Systembibliotheken
gebaut; auf anderen Systemen übernimmt das ein Arch-Container.
Die Versionsnummer wird in `VERSION` festgelegt. Auf Wayland muss ein passendes `xdg-desktop-portal` für die
Bildschirmfreigabe eingerichtet sein. GStreamer-Plugins und PipeWire werden
für Ton und AirPlay benötigt.

## Benutzung

1. Mit dem Netzwerk des Empfängers verbinden und **Chromecast** oder **AirPlay** auswählen.
2. **Geräte suchen** drücken oder die IP-Adresse des Empfängers eingeben.
   Bei einem getrennten Netz können über das Zahnrad neben der Suche zusätzliche
   Suchnetze wie `192.168.50.0/24` gespeichert werden. Das Feld ist anfangs leer;
   mehrere Bereiche mit Komma trennen.
3. **Bildschirm übertragen** drücken und bei Bedarf den Bildschirm im lokalen
   Wayland-Freigabedialog auswählen. Wenn die Freigabe gespeichert wurde,
   erscheint kein Dialog. Wenn AirPlay einen Code oder ein Passwort anfordert,
   dieses eingeben und **AirPlay-Code senden** wählen. Mit **Übertragung stoppen**
   beenden.

In einer Hyprland- oder Sway-Sitzung erstellt **Desktop erweitern** einen zusätzlichen virtuellen
Monitor. Wähle diesen Monitor im Freigabedialog aus. Beim Beenden entfernt ihn
WolfCast wieder. Bei AirPlay kann für diesen Modus eine neue Kopplung nötig sein.
Unter GNOME und KDE Plasma in einer Wayland-Sitzung erstellt das ScreenCast-
Portal den virtuellen Monitor, sofern das installierte Portal ihn anbietet.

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

Die Gerätesuche nutzt mDNS auf den aktiven Schnittstellen und prüft danach
bekannte Empfänger samt ihrem /24-Netz, zusätzliche Suchnetze sowie kleine lokale und geroutete
IPv4-Netze direkt. Große Netze werden begrenzt; ein unbekanntes Netz hinter
einem Router kann nur mit weitergeleiteter Diensterkennung oder einem
eingetragenen IP-Bereich gefunden werden. Erfolgreich verwendete Empfänger
bleiben für spätere Suchen gespeichert. Die Namen stammen bei Chromecast
aus der Cast-Geräteinformation (`/setup/eureka_info`).
Bei einem fehlenden GStreamer-Encoder die Paketinstallation oben ausführen.
Ein erreichbares, aber nicht verbundenes Gerät kann auf deaktiviertes AirPlay,
eine andere PIN, eine Firewall oder ein anderes Netzwerk hinweisen.

Wenn **Systemton übertragen** aktiviert ist, erzwingt WolfCast Audio im Sender
und lässt die lokale Ausgabe eingeschaltet. Die Monitoraufnahme enthält aber
Stille, wenn die lokale Standardausgabe stumm oder auf 0 % gestellt ist; WolfCast
zeigt diesen Zustand während der Übertragung an. Für Ton muss die lokale
Standardausgabe aktiv sein.

## Drittkomponenten

`castmirror-wolfcast` wird für jedes Paket aus dem modifizierten
[CastMirror linux-v1.0.4](https://github.com/vindeckyy/CastMirror/releases/tag/linux-v1.0.4)
Quellarchiv gebaut. `vendor/castmirror/cynap-compat.patch` korrigiert die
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
