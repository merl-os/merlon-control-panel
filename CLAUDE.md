# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What it is

A settings app for KDE Plasma 6 (C++20, Qt 6, KF6) that imitates Windows 11 Settings. It is a new interface on top of the Plasma modules (KCMs)
that are already installed: the settings themselves are not reimplemented, but the way they are drawn is changed (the “skin”).

### Names

What the user sees is **Settings** (the app) and **Merlon** (the desktop). `plasmacenter` stays in ids, files, packages and configuration, so that nothing
already installed breaks. The global themes, colours and Plasma style of `distro` are “Merlon Breeze”, because Breeze draws the applications in them; plain
“Merlon” is the theme of `../merlon-theme`, which uses the icons and the decoration from here.

The decoration keeps the name PlasmaCenter: KWin has no other id for it, writes it in `kwinrc` (`theme=`), and with another name its settings page would not
find the one in use.

## Commands

The host is immutable and has no compilers: **everything is built in the dev container** and nothing is installed on the system. The binary
runs on the host, because the KCMs, D-Bus and the user's settings are there.

```sh
scripts/dev.sh build
scripts/dev.sh test                          # builds + ctest
scripts/dev.sh test -R modulepagetest        # a single test binary
scripts/dev.sh exec env QT_QPA_PLATFORM=offscreen ./build/bin/modulepagetest <function>
scripts/dev.sh shot /path/to/output.png [kcm_id|section]   # a screenshot without opening a window
scripts/dev.sh run --list-modules            # the section of each installed module
scripts/dev.sh exec bash -c 'clang-format -i $(find src autotests -name "*.cpp" -o -name "*.h")'
scripts/dev.sh image                         # rebuilds the image after changing the Containerfile
scripts/gallery.sh <folder> [kcm_id|section…]    # opens and captures pages (all of them without arguments)
SANDBOX_COLORS=BreezeLight scripts/gallery.sh <folder>    # the same with a light theme
scripts/realmodules.sh <folder>              # tests the modules that are really installed
scripts/dev.sh distro                        # leaves the app and the theme in build/distro-root
scripts/distro.sh <folder>                   # tests the fonts and themes of build/distro-root
scripts/desktop.sh <folder>                  # captures the desktop of the distribution
scripts/dev.sh rpm && scripts/rpmtest.sh <folder> --desktop   # the packages and their checks
scripts/kinoite.sh                           # installs them on the Kinoite image; this is what CI runs
```

After a change in the skin or in `ModulePage`, run `test`, the whole of `gallery.sh` (it leaves `sheet-NN.png` sheets to review by eye) and
`realmodules.sh`. Each takes less than a minute, and they do not depend on each other.

- The container runs without network; new dependencies go in `.devcontainer/Containerfile`. Its Fedora version must match that of the host.
- `gallery.sh` and `realmodules.sh` use `sandbox.sh`: a throwaway Plasma session (virtual KWin, its own D-Bus, in-memory `$HOME`, no network or
  system bus). **Anything that changes settings is tested there**, never in the user's session. The modules that depend on the system bus (network,
  users, sound…) are empty inside; use `shot` to see them with data. With `SANDBOX_DISTRO=1` it has `build/distro-root` on top (rebuild it with
  `dev.sh distro` after each change), and `SANDBOX_THEME=dark` chooses its dark theme.
- `realmodulestest` skips itself outside `sandbox.sh`, also in `dev.sh test`.
- `shot` leaves out the modules that are only for Wayland, because it uses the `offscreen` platform, and `kcm_kscreen` sees no screen.
- Qt sends its messages to the journal if stderr is not a terminal. To see them in a script you need `QT_FORCE_STDERR_LOGGING=1` (`shot` already sets
  it).

## Architecture

- `src/core` (`plasmacenter_core`, no interface):
  - `sections.cpp`: the sections of the sidebar and the module → section table. **This is where a module is moved**; the order of the table is that of
    the screen. Modules that are not in it fall into a section according to their Plasma category, and `--list-modules` marks them as
    `[unclassified]`. The table also holds the icon of each module (a file in `src/app/icons`), and `s_names` those that are named as in Windows and not
    as in Plasma. A section with a `parent` is not in the sidebar: it is a card at the end of its parent section (`about` in System, `files` in Apps).
    Those with `ownContent` have a page of our own besides their modules (`update`, `taskbar`).
  - `ModuleCatalog`: discovers the KCMs in several plugin folders (System Settings, Info Center, Dolphin…), discards those that are not for the
    desktop or for the current platform, and searches. `HardwareWatcher` (in `src/app`) later tells it which ones are not needed because there is no
    hardware for them; they can still be opened by their id.
  - `Navigator`: the single source of truth about the visible page (section, module, history, search). QML and the window only react to it. Its *leave
    guard* can cancel leaving a module with unsaved changes.
  - `Updates`: the “Software update” page. It gathers several `UpdateSource`, which call the programs of the system (`rpm-ostree`, `flatpak`,
    `fwupdmgr`) and read their output; `updatestest` replaces them with fake programs in `PATH`. **Never try `install()` or `installOptional()` on the
    host**: they really update, and firmware cannot be undone. fwupd has a fake device for that: in a container, `TestDevices=true` under `[fwupd]` in
    `/etc/fwupd/fwupd.conf` (and `NeedsReboot=true` under `[test]`).
  - `HostName`: the name of the computer, which is changed by `systemd-hostnamed` (polkit asks for the password). `hostnametest` uses a fake one on its own
    D-Bus. **Never try `rename()` on the host.**
- Who updates what: the system, its packages and the firmware, here; the Flatpak applications, Merlon Store, where it is installed (`Store`, in
  `companions.h`; its page is `appstore:library`). `UpdateNotice` (`plasmacenter --notify-updates`) is what the timer of `data/systemd` starts, without a
  window. With automatic updates (`AutomaticUpdatePolicy=stage`) it only speaks of the system once the new version is ready. `kcm_updates` only
  configures the notifier of Discover, so it is hidden where that does not start.
- `TaskManager` (in `src/app`): the links to the Task Manager (`../merlon-taskmanager`), which opens with `taskmanager:<page>` addresses. They are only
  shown if a `.desktop` file that handles them is installed. The module → page table is here.
- `Taskbar` (in `src/app`): the Personalization → Taskbar page. It stores nothing: it sends a script to `plasmashell` over D-Bus (`evaluateScript`), which
  changes the taskbar right away, and reads the result from it. `taskbartest` runs it against fake panels on its own D-Bus.
- `src/skin` (`plasmacenter_skin`): the Windows 11 look inside the modules.
- `src/app`: `MainWindow` is QtWidgets and holds several `QQuickWidget` (sidebar and pages) that share a QML engine. It is not pure QML because some of the
  KCMs, such as the network one, are QtWidgets and could not be embedded. The C++ objects reach QML as singletons of `org.plasmacenter.core`
  (`singletons.h`). Everything but `main.cpp` goes in the `plasmacenter_ui` library, so that the tests use the same interface as the app.

### The skin

- `Skin` is a URL interceptor of the QML engine: when a module asks for certain KDE components (the table in `skin.cpp`) it gets those in
  `src/skin/*.qml`, which must have **the same interface** as the original. If a module still does not load, `ModulePage` opens it again without the skin
  and warns with “opens without the Windows 11 look”; `gallery.sh` counts it as a failure.
- The replaced file keeps the URL of the original. That is why ours import `org.plasmacenter.skin` explicitly, and reach the original through the
  absolute path `qrc:/qt/qml/org/plasmacenter/skin/original/…` (with its `qmldir`).
- The code of the module sees the `id`s of the KCMUtils components we replace: do not use common names such as `root` there.
- `SkinStyle` is a `QProxyStyle`: it draws the controls of the QtWidgets modules, and also those that the KDE desktop style paints with `QStyle` in the QML
  ones.
- `FormCards` turns the `QFormLayout`s of the QtWidgets modules into cards, also in the dialogs opened by other modules (KRunner plugins, effects,
  decorations).
- The `Kirigami.Theme` colours only work in items that are in the scene: in a loose `Item`, such as those of a singleton, they are black.
- The pale check boxes in some `gallery.sh` screenshots are the inactive window colour of Plasma (there are many windows at once), not a bug.
- `PLASMACENTER_NO_SKIN=1` turns all of the above off, to find out whether a bug comes from the skin.

### ModulePage: the delicate part

It is the only thing that writes to the user's settings; `modulepagetest` covers these rules with fake modules (`autotests/fakekcm`):

- Changes are applied right away, as in Windows, only if the module is QML, supports it and needs no authorisation. The others show “Apply”.
- Opening a module never saves anything: some mark themselves as modified when loading, so only the changes after the user has interacted count.
- `supportsInstantApply()` is asked of the inner `KQuickConfigModule`: the `KCModule` that wraps it always returns `true` (seen in KCMUtils 6.33).
- The type of module and load failures are recognised by the class KCMUtils returns (`KCModuleQml`, `KCMError`), not by the plugin folder.
- The window closes the module in `closeEvent`, with the event loop still alive. Destroying it later corrupted memory with `kcm_kwindecoration` (an
  intermittent crash on exit).
- Each module gets an empty container `QWidget` of its own, because QtWidgets KCMs install their layout directly on the parent.
- `ModuleNavigation.qml` joins the subpages of the QML modules to our navigation: it removes their title and arrow, and tells `Navigator` which ones are
  open. It depends on the internal structure of the KCMUtils wrapper (`pageStack`). Always go back with `goBack()`: some modules (users, autostart) do
  something when they get that notice.

## Distribution

`distro/` is the desktop of the Linux distribution that includes this app; the app does not use it and `dev.sh install` does not install it. Everything has
to be installable with the RPMs of `distro/plasmacenter.spec`: a new file in `rootfs` has to be added there to the list of its package, or `rpmtest.sh`
fails. For the folders and generators, see `distro/README.md`. Keep in mind:

- The colour schemes and the Plasma style are written by `tools/theme.py`, and the icon themes by `icons/make.py`: do not edit them by hand.
- KPackage does not follow links that leave the package: what both global themes share goes in a panel template
  (`layout-templates/org.plasmacenter.taskbar`).
- The Start menu, the clipboard, the quick settings, the notifications and the show desktop button are plasmoids with texts of their own, translated in
  `po/es/plasma_applet_<id>.po`. The QML pieces shared by the clipboard, the quick settings and the notifications are in `distro/widgets` and are copied when
  installing. In them:
  - `Toasts.qml` (the floating notifications) is a singleton and does not have the translation domain of the plasmoid: anything used there needs `i18ndc()`.
  - KWin does not move a notification window until it is painted again; hence the `update()` after placing them.
  - In a separate `Component`, `prop: prop` refers to itself even if there is an `id` with that name.
  - A notification without a `desktop-entry` (that of plain `notify-send`) does not stay in the list: that is a Plasma setting, not a bug.
- Do not use the `SortFilterProxyModel` of `QtQml.Models` with the models of the tray: it brings down `plasmashell` (Qt 6.12.1) when its settings are opened.
  Sorting and filtering are done in C++ (`traylist.cpp`, `trayfilter.cpp`).
- The widget of the clipboard sees what is copied with `KSystemClipboard` (`distro/clipboard`): the clipboard of Qt, which is also that of
  `org.kde.kquickcontrolsaddons`, is empty on Wayland while Plasma does not have the keyboard, and the history of Klipper leaves out images and passwords.
- The tray (`distro/tray`) is that of Plasma with another interface: its C++ cannot be used from a QML-only plasmoid, so `plugin.cpp` asks the original
  factory for the object with our metadata, and Plasma looks for the QML in our resources. A Flatpak program, such as Steam, may give the path of an icon that
  only exists inside its sandbox: `TrayIcons` replaces it with that of the app.
- `distro/sharing` shares folders (`plasmacenter-sharing`): read its README before touching it. `sharingtest` replaces the programs of the system, and
  `sharectltest` is `cargo test`. **Never share anything on the host**: it changes Samba, the firewall and SELinux. What needs the real ones is tested in the virtual
  machine of `../merlon-os` (`tests/session.sh`). Any new accounts, paths or names that end up in `smb.conf` go through the checks of `shares.cpp`.
- The screen of Ctrl+Alt+Del is that of Plasma with one more button (`shells/org.plasmacenter.desktop`, texts in `po/es/plasma_shell_<id>.po`). That shell
  package has nothing else: only the program that shows the screen may use it (`plasma-workspace/env/logout-screen.sh`), or the user's panels disappear.
- For icon sizes and visual weight, see `distro/README.md`. `Kirigami.Icon` rounds down.
- `distro/shutdown` ends the session instead of `plasma-shutdown`: read “Signing out and shutting down” in `distro/README.md` before touching it. **Never run it on
  the host**: it signs out. `merlos-shutdown-service` has to go on opening that of Plasma when ours fails. Its texts are in `po/es/merlos_shutdown.po`.
- The first boot assistant (`distro/setup`, see “First boot” in `distro/README.md`) is the only way to create an account in a new installation: whatever
  changes in it, `merlos-setup-session` has to open that of KDE when ours fails. Its texts are in `po/es/merlos_setup.po`. In it:
  - Its QML files are in the catalogue `merlos_setup`: `setupLocalizedContext()` takes the domain of the file that calls it, also in the tests.
  - The button that shows the password must never take the Tab key: `setuptest` checks it.
- The decoration uses KDecoration3, but its group in `kwinrc` is still called `org.kde.kdecoration2`.
- No Microsoft trademarks or artwork that are not free.

**No font licence is broken**: only fonts that can be redistributed are included, unmodified, with their `LICENSE.txt` and their checksums in
`distro/<font>.sha256`. Segoe UI cannot be included.

## Conventions

- GPL-3.0-or-later licence. A file with parts from another project keeps the notices of the original in its header, like those in `src/skin`.
- Everything in the repository is in English: code, comments, documentation, scripts and commit messages.
- All visible text goes through `i18nc()` and is translated in `po/es/plasmacenter.po`, which is maintained by hand; the plasmoids have a
  catalogue of their own in `po/es`. `autotests/translations.py` tells if anything is missing or left over in any language of `po`.
