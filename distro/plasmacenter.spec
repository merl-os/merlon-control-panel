# Packages of the distribution. Built with scripts/dev.sh rpm
#
#   plasmacenter            the settings app
#   plasmacenter-desktop    theme: colours, icons, style, windows, Start menu and wallpapers
#   plasmacenter-sharing    folders shared with other computers, from the menu of Dolphin and with sharectl
#   merlos-setup            first boot assistant: account, picture, look and protection
#   selawik-fonts           font of the interface, with its own licence
#   plasmacenter-defaults   the above as the default values of every account

%global project_license GPL-3.0-or-later
# %%{version} changes when the font package is declared, as it has its own.
%global app_version 0.1.0

Name:           plasmacenter
Version:        %{app_version}
Release:        29%{?dist}
Summary:        Settings application for Plasma

License:        %{project_license} AND MIT
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cargo
BuildRequires:  cmake >= 3.22
BuildRequires:  desktop-file-utils
BuildRequires:  extra-cmake-modules
BuildRequires:  gcc-c++
BuildRequires:  gettext
BuildRequires:  ninja-build
BuildRequires:  python3
BuildRequires:  fontpackages-filesystem
BuildRequires:  cmake(KDecoration3)
BuildRequires:  cmake(KF6Config)
BuildRequires:  cmake(KF6CoreAddons)
BuildRequires:  cmake(KF6Crash)
BuildRequires:  cmake(KF6DBusAddons)
BuildRequires:  cmake(KF6GuiAddons)
BuildRequires:  cmake(KF6I18n)
BuildRequires:  cmake(KF6IconThemes)
BuildRequires:  cmake(KF6KCMUtils)
BuildRequires:  cmake(KF6KIO)
BuildRequires:  cmake(KF6Kirigami)
BuildRequires:  cmake(KF6Service)
BuildRequires:  cmake(LayerShellQt)
BuildRequires:  cmake(PlasmaWaylandProtocols)
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6QuickWidgets)
BuildRequires:  cmake(Qt6WaylandClient)
BuildRequires:  libxcrypt-devel
BuildRequires:  pam-devel
BuildRequires:  pkgconfig(wayland-client)
BuildRequires:  systemd-rpm-macros
# Those of sharectl.
BuildRequires:  (crate(clap/default) >= 4.0.0 with crate(clap/default) < 5.0.0~)
BuildRequires:  (crate(serde/default) >= 1.0.0 with crate(serde/default) < 2.0.0~)
BuildRequires:  (crate(serde_json/default) >= 1.0.0 with crate(serde_json/default) < 2.0.0~)
BuildRequires:  (crate(zbus/default) >= 5.0.0 with crate(zbus/default) < 6.0.0~)
# For the tests.
BuildRequires:  appstream
BuildRequires:  breeze-icon-theme
BuildRequires:  dbus-daemon
BuildRequires:  iso-codes
BuildRequires:  kf6-qqc2-desktop-style
BuildRequires:  samba-common-tools
BuildRequires:  xkeyboard-config

Requires:       kf6-kirigami
Requires:       kf6-qqc2-desktop-style
Requires:       plasma-workspace

%description
Settings application for KDE Plasma with the layout of a modern control panel:
a sidebar with sections and pages made of cards. It shows the modules of System
Settings that are installed.

%package desktop
Summary:        Desktop theme with a centered taskbar and a Start menu
License:        %{project_license} AND MIT
Requires:       breeze-cursor-theme
Requires:       bluedevil
Requires:       breeze-icon-theme
Requires:       kf6-bluez-qt
Requires:       kf6-kdeclarative
Requires:       kf6-kirigami
Requires:       kf6-kirigami-addons
Requires:       kf6-kitemmodels
Requires:       plasma-breeze
Requires:       plasma-desktop
Requires:       plasma-nm
Requires:       plasma-pa
Requires:       plasma5support
Requires:       powerdevil
Requires:       plasma-workspace
Recommends:     %{name}%{?_isa} = %{version}-%{release}
# Merlon Store, which is pinned to the Start menu and the taskbar.
Recommends:     appstore

%description desktop
Global themes, light and dark, for KDE Plasma: color schemes, icons, Plasma
style, window decoration, wallpapers, taskbar, Start menu, notifications and
quick settings. When the session ends, shows the applications that do not let
it, to save, close or end each one. The icons are from Fluent System Icons, under the MIT license.

%package sharing
Summary:        Folders shared with other computers, with the accounts of this one
# Those of the crates inside sharectl are in sharectl-crates.txt.
License:        %{project_license} AND MIT AND Unicode-3.0
Requires:       firewalld
Requires:       iproute
Requires:       kf6-kirigami
Requires:       kf6-qqc2-desktop-style
Requires:       pam
Requires:       polkit
Requires:       samba
Requires:       samba-common-tools
Requires:       wsdd
Requires(post): policycoreutils
Requires(postun): policycoreutils
%{?systemd_requires}

%description sharing
Shares a folder from its menu in the file manager, or with sharectl from a
terminal: the name that other computers see, and which accounts and groups of
this one can open it, with their usual password. Samba serves it. It takes care
of its configuration, its passwords, SELinux and the firewall, only for the
networks that are chosen.

%package -n merlos-setup
Summary:        First boot assistant of MerlOS
License:        %{project_license}
Requires:       accountsservice
Requires:       iso-codes
Requires:       kf6-kirigami
Requires:       kf6-qqc2-desktop-style
Requires:       libkscreen
Requires:       plasma-nm
# It runs in its session, and it is the one that opens if this one fails.
Requires:       plasma-setup
Requires:       plasma-workspace
Requires:       polkit
Requires:       shadow-utils
Requires:       tzdata
Requires:       util-linux
Requires:       xkeyboard-config
Recommends:     %{name}-desktop%{?_isa} = %{version}-%{release}
Recommends:     aegis

%description -n merlos-setup
The first time that the computer starts, asks for the language, the keyboard,
the network, the account and its picture, the look, and how to protect it, all
in one go. It takes the place of plasma-setup in its own session.

%package -n selawik-fonts
Summary:        Open replacement for the Segoe UI typeface
Version:        1.01
License:        OFL-1.1-RFN
URL:            https://github.com/microsoft/Selawik
BuildArch:      noarch
Requires:       fontpackages-filesystem

%description -n selawik-fonts
Sans-serif typeface that is metric compatible with Segoe UI, in five weights.
The files are the ones that its authors published, without changes.

%package defaults
Summary:        Merlon as the default look of every account
License:        %{project_license}
BuildArch:      noarch
Requires:       %{name} = %{app_version}-%{release}
Requires:       %{name}-desktop = %{app_version}-%{release}
Requires:       selawik-fonts
Requires:       cascadia-mono-fonts
Requires:       google-noto-color-emoji-fonts
Requires:       google-noto-sans-mono-vf-fonts
Requires:       google-noto-sans-vf-fonts
Requires:       google-noto-serif-vf-fonts
Requires:       plasma-login-manager
Requires(post): dconf
Requires(postun): dconf

%description defaults
Default settings of the distribution: theme, fonts, text smoothing, taskbar and
backgrounds of the lock and login screens. What each user chooses prevails.

%prep
%autosetup
# Two licences in one package cannot have the same name.
cp distro/icons/LICENSE fluentui-system-icons.txt

%build
%cmake -G Ninja
%cmake_build

%install
%cmake_install
DESTDIR=%{buildroot} cmake --install %{_vpath_builddir} --component distro
%find_lang %{name}
%find_lang plasmacenter_sharing
for widget in clipboard notifications quicksettings showdesktop startmenu tray; do
  %find_lang plasma_applet_org.plasmacenter.${widget}
done
%find_lang plasma_shell_org.plasmacenter.desktop
%find_lang merlos_setup
%find_lang merlos_shutdown
cat plasma_applet_*.lang plasma_shell_*.lang merlos_shutdown.lang > desktop.lang

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/%{name}.desktop
%ctest

%files -f %{name}.lang
%{_bindir}/%{name}
%{_datadir}/applications/%{name}.desktop
%dir %{_datadir}/systemd/user/graphical-session.target.wants
%{_datadir}/systemd/user/graphical-session.target.wants/%{name}-updates.timer
%{_datadir}/systemd/user/%{name}-updates.service
%{_datadir}/systemd/user/%{name}-updates.timer
%dir %{_datadir}/licenses/%{name}
%license %{_datadir}/licenses/%{name}/LICENSE
%license %{_datadir}/licenses/%{name}/fluentui-system-icons.txt

%files desktop -f desktop.lang
%license LICENSE
%license fluentui-system-icons.txt
%{_libexecdir}/merlos-shutdown
%{_libexecdir}/merlos-shutdown-service
%{_datadir}/applications/org.merlos.shutdown.desktop
%{_datadir}/color-schemes/PlasmaCenter*.colors
%{_datadir}/icons/PlasmaCenter/
%{_datadir}/icons/PlasmaCenter-dark/
%{_datadir}/icons/hicolor/scalable/apps/start-here-plasmacenter.svg
%{_datadir}/plasma/desktoptheme/plasmacenter/
%{_datadir}/plasma/layout-templates/org.plasmacenter.taskbar/
%{_datadir}/plasma/look-and-feel/org.plasmacenter.dark/
%{_datadir}/plasma/look-and-feel/org.plasmacenter.light/
%{_datadir}/plasma/plasmoids/org.plasmacenter.clipboard/
%{_datadir}/plasma/plasmoids/org.plasmacenter.notifications/
%{_datadir}/plasma/plasmoids/org.plasmacenter.quicksettings/
%{_datadir}/plasma/plasmoids/org.plasmacenter.showdesktop/
%{_datadir}/plasma/plasmoids/org.plasmacenter.startmenu/
%{_datadir}/plasma/shells/org.plasmacenter.desktop/
%{_datadir}/wallpapers/Merlon*/
%{_datadir}/wallpapers/PlasmaCenter/
%{_libdir}/qt6/plugins/org.kde.kdecoration3/org.plasmacenter.decoration.so
%{_libdir}/qt6/plugins/plasma/applets/org.plasmacenter.tray.so
%dir %{_libdir}/qt6/qml/org/plasmacenter
%{_libdir}/qt6/qml/org/plasmacenter/clipboard/

%files sharing -f plasmacenter_sharing.lang
%license LICENSE
%dir %{_datadir}/licenses/%{name}-sharing
%license %{_datadir}/licenses/%{name}-sharing/sharectl-crates.txt
%{_bindir}/plasmacenter-sharing
%{_bindir}/sharectl
%{_datadir}/dbus-1/system-services/org.plasmacenter.Sharing.service
%{_datadir}/dbus-1/system.d/org.plasmacenter.Sharing.conf
%{_datadir}/polkit-1/actions/org.plasmacenter.sharing.policy
%{_datadir}/selinux/packages/targeted/plasmacenter_sharing.cil
%{_libdir}/qt6/plugins/kf6/kfileitemaction/plasmacenter_sharingaction.so
%{_libdir}/security/pam_plasmacenter_sharing.so
%{_libexecdir}/plasmacenter-sharingd
%{_unitdir}/plasmacenter-sharing.service

%files -n merlos-setup -f merlos_setup.lang
%license LICENSE
%{_libexecdir}/merlos-first-session
%{_libexecdir}/merlos-setup
%{_libexecdir}/merlos-setup-helper
%{_libexecdir}/merlos-setup-session
%{_prefix}/lib/tmpfiles.d/merlos-setup.conf
%{_datadir}/polkit-1/actions/org.merlos.setup.policy
%{_datadir}/polkit-1/rules.d/50-merlos-setup.rules
%{_datadir}/plasma/avatars/MerlOS/

%files -n selawik-fonts
%license %{_datadir}/fonts/selawik/LICENSE.txt
%dir %{_datadir}/fonts/selawik
%{_datadir}/fonts/selawik/*.ttf

%files defaults
%license LICENSE
%config(noreplace) %{_sysconfdir}/dconf/db/distro.d/30-text-rendering
%config(noreplace) %{_sysconfdir}/fonts/conf.d/54-windows-like-fonts.conf
%config(noreplace) %{_sysconfdir}/xdg/kdeglobals
%config(noreplace) %{_sysconfdir}/xdg/kicker-extra-favoritesrc
%config(noreplace) %{_sysconfdir}/xdg/kscreenlockerrc
%config(noreplace) %{_sysconfdir}/xdg/kwinrc
%config(noreplace) %{_sysconfdir}/xdg/plasma-workspace/env/logout-screen.sh
%config(noreplace) %{_sysconfdir}/xdg/plasma-workspace/env/text-rendering.sh
%{_prefix}/lib/plasmalogin/plasmalogin.conf.d/50-plasmacenter.conf

%post defaults
dconf update || :

%postun defaults
dconf update || :

%post sharing
# Lets the sign-in tell the password to the service. While an image is being built there is no SELinux to load it into.
if [ -d %{_sysconfdir}/selinux/targeted ] && semodule -n -s targeted -X 200 -i %{_datadir}/selinux/packages/targeted/plasmacenter_sharing.cil; then
  selinuxenabled && load_policy
fi || :
%systemd_post plasmacenter-sharing.service

%preun sharing
%systemd_preun plasmacenter-sharing.service

%postun sharing
if [ $1 -eq 0 ] && [ -d %{_sysconfdir}/selinux/targeted ]; then
  semodule -n -s targeted -X 200 -r plasmacenter_sharing >/dev/null 2>&1 && selinuxenabled && load_policy
fi || :
%systemd_postun_with_restart plasmacenter-sharing.service

%changelog
* Sat Jan 02 2027 Merlon - 0.1.0-29
- First boot assistant: stream real per-protection progress from aegisctl instead of revealing built-in rows on a fixed timer

* Fri Jan 01 2027 Merlon - 0.1.0-28
- First boot assistant: do not start plasmashell or ksplash in the plasma-setup session so its empty top "Add Widgets" panel never shows, and wait for the logout D-Bus call before exiting

* Fri Jan 01 2027 Merlon - 0.1.0-27
- Pin Security, Task Manager and Media Player in the Start menu, in place of System Monitor

* Thu Dec 31 2026 Merlon - 0.1.0-26
- Signing out, restarting and shutting down show the applications that do not let it, to save, close or end each one

* Thu Dec 31 2026 Merlon - 0.1.0-25
- The settings take care of the system and the firmware, and say it in a notification; where Merlon Store is installed, the applications are left to it

* Thu Dec 31 2026 Merlon - 0.1.0-24
- The window that shares a folder opens with its final size

* Tue Dec 29 2026 Merlon - 0.1.0-23
- Four more wallpapers, full of pieces: Cascade, Aurora, and DNA in two ways, one of them as an M

* Tue Dec 29 2026 Merlon - 0.1.0-22
- The clipboard of the taskbar puts the files together by kind when they are many, and tells what a folder has in it

* Tue Dec 29 2026 Merlon - 0.1.0-21
- The right button works again on the applications of the Start menu

* Tue Dec 29 2026 Merlon - 0.1.0-20
- The pages of the first boot assistant were empty, and Security opened its own on top of it and asked about connections

* Tue Dec 29 2026 Merlon - 0.1.0-19
- New package: folders shared with other computers, from their menu and with sharectl

* Tue Dec 29 2026 Merlon - 0.1.0-18
- Button at the end of the taskbar that shows the desktop

* Tue Dec 29 2026 Merlon - 0.1.0-17
- Pin Merlon Store instead of Discover

* Tue Dec 29 2026 Merlon - 0.1.0-16
- Clipboard in the taskbar: what is copied, clear it, and when it is cleared on its own

* Tue Dec 29 2026 Merlon - 0.1.0-15
- First boot assistant of MerlOS, in the merlos-setup package
- Wallpaper Facets, with the logo

* Mon Dec 28 2026 Merlon - 0.1.0-14
- Nine more wallpapers, three of them also with the logo. Ribbons is the default one

* Mon Dec 28 2026 Merlon - 0.1.0-13
- Icons of the side menus, the Task Manager and Security, in the icon theme

* Fri Dec 25 2026 Merlon - 0.1.0-10
- The app is called Settings, and the look of the desktop, Merlon

* Fri Dec 25 2026 PlasmaCenter - 0.1.0-9
- Screen of Ctrl+Alt+Del: button for the Task Manager, if it is installed

* Thu Dec 24 2026 PlasmaCenter - 0.1.0-8
- Quick settings: choose the speakers and the microphone, and its gain, next to the volume

* Thu Dec 24 2026 PlasmaCenter - 0.1.0-7
- Tray: the widgets of the system are behind the arrow only while they are in use
- Quick settings: list of Bluetooth devices, and night light and energy saver that do what they say

* Thu Dec 24 2026 PlasmaCenter - 0.1.0-6
- Page for the taskbar in Personalization: size, space between the icons, and which ones are in sight

* Thu Dec 24 2026 PlasmaCenter - 0.1.0-5
- More room around the icons of the taskbar

* Thu Dec 24 2026 PlasmaCenter - 0.1.0-4
- Icons of the applications in the taskbar in order: the chosen ones in sight and the rest behind an arrow
- Icons that a Flatpak application gives only inside its sandbox, like the one of Steam, are found
- Larger icons in the taskbar, in its panels and in the settings application

* Wed Dec 23 2026 PlasmaCenter - 0.1.0-3
- The name of the computer can be changed from Home, System and About
- Applications from Fedora's Flatpak repository are no longer offered as updates once they are up to date

* Wed Dec 23 2026 PlasmaCenter - 0.1.0-2
- System and application updates in the settings application
- Widgets for the notifications and the quick settings in the taskbar
- Title bar buttons in their place when the theme is applied with windows open

* Wed Dec 23 2026 PlasmaCenter - 0.1.0-1
- First package
