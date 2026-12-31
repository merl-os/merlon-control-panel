# Merlon Control Panel

[![CI](https://github.com/merl-os/merlon-control-panel/actions/workflows/ci.yml/badge.svg)](https://github.com/merl-os/merlon-control-panel/actions/workflows/ci.yml)

A settings app for KDE Plasma 6 with the look and the layout of Windows 11 Settings. It does not reimplement the settings: it loads
the same modules (KCMs) as Plasma System Settings. It also holds the desktop of [MerlOS](https://github.com/merl-os/merlon-os): Start
menu, taskbar, quick settings, notifications, windows, icons and fonts.

The app is shown as Settings. The program, the packages and the configuration are still called `plasmacenter`, its first name.

![The Home page](docs/screenshot.png)

## What it includes

- Every desktop module of System Settings and Info Center, plus those of Dolphin, the trash and KRunner, in the sections of Windows 11.
  Those for hardware that is not connected are hidden.
- The settings of KRunner plugins, effects and decorations open from the list of their module, as in Plasma. Only the modules for mobile,
  those that are only for X11 (on Wayland) and the front page of System Settings are left out.
- Names, descriptions and icons (Fluent, MIT licence) like those of Windows 11 on the pages that also exist there; the search still finds
  the names of Plasma.
- Windows 11 cards, switches and controls inside the modules too, in light and dark.
- System updates (rpm-ostree) with the packages added to it, and those of the firmware (fwupd), on a single page like Windows Update: check,
  install, restart, and which version is installed. Firmware is optional: each device is updated when you ask for it. Apps (Flatpak) are left to
  [Merlon Store](https://github.com/merl-os/merlon-store); where it is not installed, they are on this page too.
- A notification says, once for each version, that the system only has to restart to use what it has downloaded, or that there is something to
  install. It takes the place of that of Discover, which has to be turned off apart: MerlOS does, and elsewhere an account does it with a
  `~/.config/autostart/org.kde.discover.notifier.desktop` that says `Hidden=true` under `[Desktop Entry]`.
- The name of the computer can be changed from Home, System or About, with the password of an administrator.
- Changes are saved right away in the modules that support it; the others show “Apply”.

The interface is in English and Spanish. Still pending: the grid of wallpapers keeps the dark background of Plasma.

## Install

You need Podman. It is built in a Fedora 45 container without access to `$HOME`, D-Bus or the network.

```sh
scripts/dev.sh image               # once: prepares the container (this does need the network)
scripts/dev.sh install             # for your user only, in ~/.local
scripts/dev.sh uninstall
```

For the whole system, and with the desktop theme, there are [RPM packages](distro/README.md#packages).

## Development

```sh
scripts/dev.sh run                 # builds and opens the app
scripts/dev.sh run kcm_kscreen     # opens a module (or a section: network)
scripts/dev.sh test                # builds and runs the tests
```

The binary runs on the host against the libraries of Plasma. `scripts/gallery.sh` and `scripts/realmodules.sh` open the installed modules in a
throwaway Plasma session, without touching your settings. `scripts/dev.sh` without arguments lists the other commands. The folder can also be
opened as a dev container in your editor.

| Folder | Contents |
| --- | --- |
| `src/core` | Sections, module catalogue, navigation and updates, without interface |
| `src/skin` | The Windows 11 look inside the modules |
| `src/app` | The window and its pages |
| [`distro`](distro/README.md) | The desktop: themes, icons, Start menu, taskbar, notifications, quick settings, windows, wallpapers and fonts |
| [`distro/sharing`](distro/sharing/README.md) | Folders shared with other computers, from Dolphin and with `sharectl` |
| `autotests` | Tests, with fake modules |

## Licence

[GPL-3.0-or-later](LICENSE), with these exceptions, which keep their own:

- Fluent System Icons (`src/app/icons`, `distro/icons/fluent`): MIT, © Microsoft.
- Selawik font (`distro/rootfs/usr/share/fonts/selawik`): OFL 1.1, © Microsoft.
- `.clang-format`: MIT, from KDE.

The files in `src/skin` that take the place of KDE components keep parts of them; their header names the original authors. This project is not
related to Microsoft.
