%global debug_package %{nil}
# Do not strip, transform or replace the accepted prebuilt executable.
%global __os_install_post %{nil}

Name:           harbour-ragtime-racer
Version:        1.0.0
Release:        1
Summary:        Ragtime Racer - The Missing Songbook
License:        GPL-2.0-or-later (project contributions); see bundled third-party notices
ExclusiveArch:  aarch64
Source0:        %{name}-%{version}-payload.tar.gz
Requires:       SDL2
Requires:       SDL2_image
Requires:       SDL2_mixer
Requires:       libhybris-libEGL
Requires:       libhybris-libGLESv2

%description
Offline native downhill racing game for the Callback 8020, with a
locally rendered ragtime soundtrack and Canadian mountain setting.
Native downhill racing for Callback 8020, with a ragtime soundtrack.

%prep
%setup -q -n %{name}-%{version}-payload

%build
# Packaging only: the native executable is already cross-compiled.

%install
mkdir -p %{buildroot}
cp -a usr %{buildroot}/

%files
%defattr(-,root,root,-)
/usr/bin/harbour-ragtime-racer
/usr/bin/harbour-ragtime-racer-engine
/usr/share/harbour-ragtime-racer
/usr/share/applications/harbour-ragtime-racer.desktop
/usr/share/icons/hicolor/*/apps/harbour-ragtime-racer.png
/usr/share/doc/harbour-ragtime-racer
