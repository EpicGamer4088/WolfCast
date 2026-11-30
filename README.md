# WolfCast

WolfCast ist eine kleine Omarchy-App, die den Linux-Bildschirm über AirPlay an
einen WolfVision Cynap sendet. Die Windows-EXE `vSolutionCast.exe` verwendet laut
WolfVision ein eigenes, nicht dokumentiertes Übertragungsprotokoll. WolfCast
verwendet deshalb **AirPlay**, das Cynap ebenfalls unterstützt. Funktionen wie
Windows-Treiber, virtueller Zweitmonitor, Touchback und proprietäre
vSolution-Cast-Steuerbefehle sind hier nicht implementiert.

Die App wurde ohne erreichbaren Cynap gebaut und gestartet. Die tatsächliche
Kompatibilität mit deinem Cynap-Modell und dessen Konfiguration muss vor Ort
geprüft werden. AirPlay muss auf der betreffenden Cynap-Netzwerkschnittstelle
aktiv sein. Rechner und Cynap müssen über LAN oder WLAN erreichbar sein.

## Installation

Im Projektordner:

```sh
./bin/install-user
```

Damit sind App und der geprüfte `doubletake`-Sender im Benutzerkonto installiert.
Für Omarchy startet man **WolfCast** danach über `Super + Space`. Der Sender
benötigt GStreamer-Plugins und PipeWire. Falls die unten genannten Checks
fehlschlagen, fehlen Systempakete; installiere sie einmalig mit:

```sh
sudo pacman -S --needed gstreamer gst-plugins-base gst-plugins-good \
  gst-plugins-bad gst-plugins-ugly gst-libav gst-plugin-pipewire \
  xdg-desktop-portal xdg-desktop-portal-hyprland avahi
```

Alternative als Arch-Paket: `./bin/install`. Das Paket enthält App und
doubletake und zieht die Laufzeitpakete nach. Es erfordert sudo für die
Paketinstallation.

## Benutzung

1. Mit dem Netzwerk des Cynap verbinden.
2. **Geräte suchen** drücken oder die IP-Adresse vom Cynap-Bildschirm eingeben.
3. Wenn der Cynap für **AirPlay** eine PIN verlangt, die aktuelle PIN vom
   Bildschirm eingeben. Bei der nächsten Sitzung die neue PIN eingeben.
4. **Bildschirm übertragen** drücken und die Wayland-Bildschirmfreigabe
   bestätigen. Mit **Übertragung stoppen** beenden.

Die PIN von Windows+K gehört zum Miracast-Verbindungsweg. Je nach Cynap-
Konfiguration kann AirPlay eine eigene PIN verlangen. Eine Miracast-PIN allein
garantiert daher keinen AirPlay-Zugang.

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
~/.local/bin/doubletake -version
```

Die Gerätesuche nutzt `avahi-browse`; in Netzwerken ohne mDNS funktioniert
weiterhin die manuelle IP-Eingabe. Bei einem fehlenden GStreamer-Encoder die
Paketinstallation oben ausführen. Ein erreichbares, aber nicht verbundenes
Gerät kann auf deaktiviertes AirPlay, eine andere PIN, eine Firewall oder ein
anderes Netzwerk hinweisen.

## Drittkomponente

`vendor/doubletake.tar.gz` ist die unveränderte Linux-Version v0.7.0 von
[omarroth/doubletake](https://github.com/omarroth/doubletake/releases/tag/v0.7.0).
SHA-256: `c637d16828455a211469114de3aebc0c32d0740038f765348f8123102d4d49bc`.
Sie ist LGPL-3.0-or-later mit beigefügten GPL-Lizenzteilen; siehe
`vendor/extracted/usr/share/licenses/doubletake/`.

WolfVision-Dokumente: [Protokoll und PIN](https://wolfvision.com/media/986/download/security-white-paper-cynap-systems.pdf?v=8),
[Chromecast unter Linux und AirPlay am Cynap](https://wolfvision.com/wolf/Cynap-Core-PRO_Quick-Start-Guide.pdf).
