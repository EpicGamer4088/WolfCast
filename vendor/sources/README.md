# Quellcode der mitgelieferten Sender

Die Archive enthalten den vollständigen Quellstand der modifizierten, im
Arch-Paket mitgelieferten Sender. Sie wurden aus den unten genannten
Upstream-Commits mit den danebenliegenden WolfCast-Patches erzeugt. Die
Original-Lizenztexte und Build-Dateien sind in den Archiven enthalten.

| Sender | Upstream-Commit | Patch | Quellarchiv |
| --- | --- | --- | --- |
| CastMirror | `ab30ba8def7c253fcbd77430d3a698b16b5141ed` | `../castmirror/cynap-compat.patch` | `castmirror-1.0.4-wolfcast-source.tar.gz` |
| Doubletake | `3c768321b21e56b6a2581a498f1be56a98670e4d` | `../doubletake-cynap-pairing.patch` | `doubletake-0.7.0-wolfcast-source.tar.gz` |

Dateien prüfen: `sha256sum -c SHA256SUMS` in diesem Verzeichnis.

Doubletake wird mit Go 1.25 gebaut. Die benötigten Go-Module liegen samt
Lizenzdateien im Archiv unter `vendor/`:

```sh
tar -xzf doubletake-0.7.0-wolfcast-source.tar.gz
cd doubletake
go build -mod=vendor -trimpath -ldflags='-s -w -X doubletake/internal/version.Version=v0.7.0-wolfcast -X doubletake/internal/version.Commit=3c768321b21e' -o doubletake-wolfcast ./cmd/doubletake
```

CastMirror benötigt CMake, Ninja, C++20 und die in seiner `CMakeLists.txt`
genannten Entwicklungsbibliotheken (unter anderem Protobuf, OpenSSL,
PipeWire, GLib, FFmpeg, Opus und nlohmann-json):

```sh
tar -xzf castmirror-1.0.4-wolfcast-source.tar.gz
cmake -S castmirror -B castmirror/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCASTMIRROR_BUILD_GUI=OFF -DBUILD_TESTING=OFF
cmake --build castmirror/build -j4
```

Für andere Linux-Distributionen müssen diese Sender gegen deren eigene
Bibliotheken neu gebaut werden. Die Archive ändern die Lizenzen der
Upstream-Projekte nicht.
