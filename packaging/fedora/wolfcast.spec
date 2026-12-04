Name:           wolfcast
Version:        %{wolfcast_version}
Release:        1%{?dist}
Summary:        Screen sharing to WolfVision Cynap via Google Cast or AirPlay
License:        LicenseRef-PolyForm-Noncommercial-1.0.0 AND LGPL-3.0-or-later AND Apache-2.0
URL:            https://github.com/EpicGamer4088/WolfCast
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  golang
BuildRequires:  make
BuildRequires:  patch
BuildRequires:  ninja-build
BuildRequires:  pkgconf-pkg-config
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  protobuf-devel
BuildRequires:  protobuf-compiler
BuildRequires:  openssl-devel
BuildRequires:  opus-devel
BuildRequires:  ffmpeg-free-devel
BuildRequires:  pipewire-devel
BuildRequires:  pulseaudio-libs-devel
BuildRequires:  libX11-devel
BuildRequires:  libXext-devel
BuildRequires:  libXrandr-devel
BuildRequires:  libXfixes-devel
BuildRequires:  libXdamage-devel
BuildRequires:  libXcomposite-devel
BuildRequires:  glib2-devel
BuildRequires:  json-devel
BuildRequires:  gstreamer1-devel
BuildRequires:  gstreamer1-plugins-base-devel
Requires:       gstreamer1
Requires:       gstreamer1-plugins-base
Requires:       gstreamer1-plugins-good
Requires:       gstreamer1-plugins-bad-free
Requires:       gstreamer1-plugin-openh264
Requires:       pipewire-gstreamer
Requires:       xdg-desktop-portal
Requires:       qt6-qtwayland
Requires:       pulseaudio-utils
Requires:       avahi
Requires:       avahi-tools
Requires:       iproute

%description
WolfCast shares a Linux screen with WolfVision Cynap receivers using Google Cast
or AirPlay. It includes locally rebuilt CastMirror and Doubletake senders.

%prep
%autosetup

%build
./bin/build-all

%check
./bin/test

%install
./bin/stage-package %{buildroot}

%files
/usr/bin/wolfcast
/usr/bin/castmirror-wolfcast
/usr/bin/doubletake-wolfcast
/usr/share/applications/wolfcast.desktop
/usr/share/icons/hicolor/scalable/apps/wolfcast.svg
%license /usr/share/licenses/wolfcast/LICENSE
%license /usr/share/licenses/wolfcast/NOTICE
%license /usr/share/licenses/wolfcast/THIRD_PARTY_NOTICES.md
%license /usr/share/licenses/wolfcast/DOUBLETAKE-LICENSE
%license /usr/share/licenses/wolfcast/DOUBLETAKE-COPYING.GPL
%license /usr/share/licenses/wolfcast/CASTMIRROR-LICENSE
%license /usr/share/licenses/wolfcast/CASTMIRROR-NOTICE

%changelog
* Fri Dec 04 2026 Tim Platzer <noreply@github.com> - 1.0.0-1
- Release WolfCast 1.0

* Thu Dec 03 2026 Tim Platzer <noreply@github.com> - 0.6.3-1
- Remove misleading local volume warnings for system audio

* Thu Dec 03 2026 Tim Platzer <noreply@github.com> - 0.6.2-1
- Present desktop extension as a supported feature

* Thu Dec 03 2026 Tim Platzer <noreply@github.com> - 0.6.1-1
- Add resolution settings for the extended monitor

* Thu Dec 03 2026 Tim Platzer <noreply@github.com> - 0.6.0-1
- Request a fresh screen selection for every Wayland session
- Include experimental desktop extension and expanded AirPlay support

* Thu Dec 03 2026 Tim Platzer <noreply@github.com> - 0.5.4-1
- Add experimental desktop extension and improve Cast connection diagnostics

* Wed Dec 02 2026 Tim Platzer <noreply@github.com> - 0.5.3-1
- Include nearby receivers when searching from a known device address

* Wed Dec 02 2026 Tim Platzer <noreply@github.com> - 0.5.2-1
- Search across local interfaces, routed networks, and saved receiver ranges

* Wed Dec 02 2026 Tim Platzer <noreply@github.com> - 0.5.1-1
- Follow the desktop accent color on GNOME and Qt desktops

* Tue Dec 01 2026 Tim Platzer <noreply@github.com> - 0.5.0-1
- Build native sender binaries on the target distribution
