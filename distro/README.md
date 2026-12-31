# The desktop

Everything the distribution adds to a Fedora with Plasma to look like Windows 11. It is installed with RPM packages, which work the same on Fedora, on
Kinoite and in an image of your own.

## Packages

```sh
scripts/dev.sh rpm                       # builds them in build/rpm/RPMS and runs the tests
scripts/rpmtest.sh <folder> --desktop    # checks them without installing anything on this computer
scripts/kinoite.sh                       # installs them on the Kinoite image; this is what CI runs
```

| Package | Contents |
| --- | --- |
| `plasmacenter` | The settings app |
| `plasmacenter-desktop` | Light and dark global themes, “Merlon Breeze”: colours, icons, Plasma style, window decoration, taskbar, tray, clipboard, Start menu, notifications, quick settings, wallpapers, splash screen, and the screen of what does not let the session end |
| `plasmacenter-sharing` | Folders shared with other computers, from their menu and with `sharectl`: see [`sharing/`](sharing/README.md) |
| `selawik-fonts` | The font of the interface, with its licence |
| `merlos-setup` | The assistant of the first boot: account, picture, look and protection. It takes the place of `plasma-setup`, which it needs |
| `plasmacenter-defaults` | Makes the above what any new account sees. Brings the others and the fonts from Fedora |

With only the first two and the font, nothing changes until the theme is chosen in Personalization → Themes. With `plasmacenter-defaults` it is the default, also for the
background of the lock and login screens; whatever each user has chosen takes priority.

In the `Containerfile` of the image:

```dockerfile
COPY build/rpm/RPMS/ /tmp/rpms/
RUN dnf install -y $(find /tmp/rpms -name '*.rpm' ! -name '*-debug*') && rm -rf /tmp/rpms
```

On an installed Kinoite, use `rpm-ostree install` with the same files. That does not work for updating, because it does not replace a local package with another:
the old ones have to be removed in the same command, with `rpm-ostree uninstall plasmacenter plasmacenter-desktop plasmacenter-defaults plasmacenter-sharing merlos-setup selawik-fonts` and an
`--install=<file>` for each of the new ones. The packages are not signed and are built for the Fedora of the dev container (45): the decoration uses a KDE
interface that may change between versions of Plasma, and has to be rebuilt for each one. The tray uses internal pieces of that of Plasma; if they are ever
missing, the default one is shown.

## Where everything comes from

| Folder | What it is |
| --- | --- |
| `rootfs/` | Files copied as they are to `/usr` and `/etc` |
| `widgets/` | QML pieces used by several plasmoids; they are copied into each one when installing |
| `clipboard/` | What the widget of the clipboard needs from C++: seeing what is copied |
| `decoration/` | Window decoration (C++, KDecoration3) |
| [`sharing/`](sharing/README.md) | Folders shared with other computers (C++, QML and Rust) |
| `tray/` | The tray of the taskbar (C++ and QML on top of that of Plasma) |
| `shutdown/` | What ends the session, with the applications that do not let it (C++ and QML) |
| `setup/` | The first boot assistant (C++ and QML), its helper and its avatars |
| `icons/` | `icons.map` says which drawing each KDE name has; `make.py` generates both themes at build time |
| `tools/theme.py` | Generates the colour schemes and the Plasma style in `rootfs`. **Do not edit them by hand** |
| `tools/wallpapers/` | Draws the wallpapers with Blender: `make.py [scene…]`, on the host and with [uv](https://docs.astral.sh/uv/). `--draft` to try a change |
| `tools/wallpaper.sh` | Generates the Silk one, which came before (`scripts/dev.sh exec distro/tools/wallpaper.sh`) |
| `tools/avatars/make.py` | Draws the avatars and the pictures of the first boot assistant, in 3D with Blender (`uv run`, needs the network the first time) |
| `tools/previews.sh` | Makes the previews of the themes again from the screenshots of `desktop.sh` |
| `plasmacenter.spec` | The packages |

To add an icon: its line in `icons/icons.map`, and `icons/make.py --import <icons folder of the @fluentui/svg-icons package>`, which copies the missing drawings
to `icons/fluent`. Those that Fluent does not have are in `icons/own`, and all other names use those of Breeze.

The apps of Merlon ask the theme for their icons with the names of KDE, and do not bring their own. The coloured ones of the side menus are in
`[preferences-color]`, drawn for 20 px. Two of them have a name of ours, because KDE has none for them: `merlon-home` and `merlon-computer`.

## Checks

`scripts/dev.sh distro` leaves in `build/distro-root` the same as the packages install. With that, in a throwaway session and without touching the system:

- `scripts/desktop.sh <folder>`: captures the desktop, the menu, the windows, the notifications, the quick settings and the tray in light and dark.
  `tools/trayitems.py` provides the fake apps shown in it, and `tools/fakedevices.py` and `tools/fakesound.sh`, the Bluetooth, the power modes and the sound with
  which the buttons of the quick settings are pressed. The screen of Ctrl+Alt+Del is tried there too.

## First boot

`merlos-setup` asks for everything at once: language, region, keyboard, network, name of the computer, account, picture, look and the protections of Merlon
Defender. Until the last button nothing changes in the computer, except the network.

1. `plasma-setup.service` opens the session of the user `plasma-setup`, and that session, what the `Exec=` of
   `/usr/share/plasma-setup/plasma-setup.desktop` says. The image changes it to `merlos-setup-session`.
2. `merlos-setup-session` opens `merlos-setup`. If it ends with anything but 0, because it fails or because somebody has chosen it in the menu to shut down,
   it opens the assistant of Plasma. **This cannot be removed:** without an account nobody can use the computer. The same if the installer has already
   created one, because ours always creates another.
3. The last button calls `merlos-setup-helper` with `pkexec`, and what has been chosen in its input. It trusts nothing that it reads, only `plasma-setup` can
   call it, and only while there is no account.
4. Without an account it stops and undoes it, and it can be tried again. Anything else that fails is only told, as it can be changed later.
5. The protections are turned on by `aegisctl setup --finish` in the name of the new account, so what is left out is not recommended again. If they fail, for
   example without internet, the assistant of Security opens in the first session.
   Meanwhile, `EndPage.qml` tells one after another what protects the computer (`Strengths.qml`). Only what is true: what comes with the system, if its files
   are there (`Setup::builtIn()`), and what has been chosen, which is not marked until the helper says that it works. The wait is never longer because of it.
6. `merlos-first-session` puts the wallpaper and the accent colour in the first session, because only a running Plasma can, and deletes its entry.

`build/bin/merlos-setup --windowed` opens it without changing anything: `Setup::isReal()` is only true in the session of `plasma-setup`. `--page <name>` starts
in one of them. `setuptest` goes through it with the keyboard, and `SETUPTEST_SHOTS=<folder>` saves a picture of each page; `setuphelpertest` checks what is
done as administrator, in a pretended computer. **Never run the helper on the host.**

## Taskbar

There are four pieces on the right, as in Windows 11:

- `org.plasmacenter.tray`: the icons of other apps and what is not in the other three. Only those chosen by the user stay in sight, plus those that ask for
  attention, and the camera and the keyboard when they are needed. The rest are behind the arrow, with their name: the apps always, and the widgets of Plasma only
  while they have something to say (a print job, a USB drive). In its settings, or by right-clicking the arrow, “Show all icons” brings them all out.
- `org.plasmacenter.clipboard`: dim when nothing is copied, with a dot when something is. It opens what it is (the text, the image or the files; a password is
  only named; more than three files are put together by kind), clears it, and chooses when it is cleared on its own. “Clear now” also takes it out of the
  history of Plasma, except what has a star. The time belongs to Merlon Security, which does the clearing: it is asked and changed with `aegisctl privacy
  clipboard`, and without that program its row does not show.
- `org.plasmacenter.quicksettings`: network, sound and battery in one button. The wheel changes the volume and the middle button mutes. Inside, pressing a button
  always does what it says; the arrow of those that have one (network, Bluetooth and volume) shows what to choose from without leaving the panel, and the settings
  are reached with the right button or from that list. That of the volume has the outputs, the microphones and their gain. Those lists
  grow up to 40% of the height of the screen (never less than 420 px), and then they scroll. The night light comes on for the whole
  day; if the settings make it follow the sun, it is only suspended.
- `org.plasmacenter.notifications`: the clock, with the list of notifications and the calendar. A click on a notification does its action; without one, it opens
  the address that it brings or, if there is none, the window of its application. Plasma takes the action away when the program that sent it is closed, and
  when it leaves the screen, so in the list it is usually the other two.

After them, in the corner of the screen, `org.plasmacenter.showdesktop` is a thin line: a click hides all the windows, and another one brings them back.
KWin does it, as with Meta+D, and tells the widget when it ends in another way. The one of Plasma does the same with an icon as big as those of the applications.

The `org.plasmacenter.taskbar` template removes from the tray those of Plasma that they replace. A panel that already exists does not change when the package is
updated: apply the theme again, ticking the desktop layout too. If only the tray is missing, `scripts/usetray.sh` changes it without moving anything else, and
`--undo` brings back that of Plasma. The clipboard and the show desktop button are put there from Personalization → Taskbar.

### Size of the icons

They have to be easy to see at any scale, and weigh the same as each other. In logical pixels:

| Where | Box | Drawing |
| --- | --- | --- |
| Apps in the taskbar and Start button | 32 | about 27 |
| Tray, clipboard, quick settings and bell | 20 | about 16 |
| Row of the settings app, with two lines of text | 24 | about 20 |
| Arrows and buttons next to a text | 20 | about 16 |

- `Kirigami.Icon` goes down to the previous icon size (16, 22, 32…): a box of 20 is drawn at 16. Where that is not wanted, `roundToIconSize: false`.
- Each app draws its tray icon in its own way: some fill the canvas and others leave half of it empty. `trayicons.cpp` measures what is drawn and adjusts the
  scale: smaller for solid ones, larger for those that take up very little.
- In the taskbar the icon goes up 1 px, because the line below has some weight too. The taskbar is 52 px high, with 56 from one icon to the next: with 48, the ones
  that fill their canvas almost touched the line and looked cramped. From 56 px high, Plasma moves on to icons of 48.
- Check it at several scales: `SANDBOX_SCALE` at 1, 1.25, 1.7 and 2.

Those are the defaults. They can be changed in Personalization → Taskbar:

| Setting | Values | What it stores |
| --- | --- | --- |
| Size of the taskbar | 38, **52** or 68 high | The height of the panel: Plasma makes the icons 22, 32 or 48 |
| Spacing | 0, **1** or 3 | `iconSpacing` of the task manager widget |
| Icons next to the clock | 16, **20** or 24 | `iconSize` of the tray, the clipboard, the quick settings and the notifications |
| Clipboard | no or **yes** | Whether the widget is there. Without it, that of Plasma goes back to the tray: one of the two has to be there to keep the history |
| Show all | **no** or yes | `showAllItems` of the tray |
| Show desktop button | no or **yes** | Whether the widget is there |

A new widget with icons next to the clock must also have `iconSize` in its `main.xml`, and be in the `own` list of `src/app/taskbar.cpp`.

## Ctrl+Alt+Del

It is the screen of Plasma with one more button, the Task Manager, as in Windows. It is only there if a `taskmanager.desktop` is installed, and not when the
screen just asks to confirm a restart or a shutdown.

- Plasma takes that screen from its shell package, which belongs to another RPM. `shells/org.plasmacenter.desktop` is a shell with nothing else: it loads that of
  Plasma and puts the button in. Whatever it does not have, Plasma takes from its own.
- `logout-screen.sh` makes only the program that shows the screen use it, with a D-Bus service that lasts as long as the session. **Do not set
  `PLASMA_DEFAULT_SHELL` for the whole session**: the panels are stored under the name of the shell, and the user would find new ones.
- It is in `plasmacenter-defaults`, and takes effect when you sign in again.

## Signing out and shutting down

`merlos-shutdown` (`shutdown/`) ends the session instead of `plasma-shutdown`, with its name on D-Bus (`org.kde.Shutdown`), so everything that signs out,
restarts or shuts down goes through it. If the applications close at once, nothing is seen. If not, after a second and a half it covers the screen with
those that are left, as Windows does, and with each one it can be done what it lets: save and close, answer to what it asks, close it again, or force it.
When none is left it goes on by itself. It never ends one that has not closed until the user says so; KWin does it after two minutes.

1. The order is that of `plasma-shutdown`, and has to stay the same: `ksmserver` closes the applications of X11 that know how to save themselves,
   `plasma-fallback-session-save` writes down what to open the next time, the windows are closed, the services are stopped and, last, the computer.
   **When Plasma changes its `shutdown.cpp`, look at ours.**
2. The windows come from KWin, by the protocol of the taskbar. It only tells them to the program named in `org.merlos.shutdown.desktop`. Without them, or if the
   screen cannot be shown, it is KWin that closes them, as in Plasma.
3. A window with another above it that is its dialog is asking something. Which ones do not respond, KWin says: in the title of their windows,
   and with a `kwin_killer_helper`.
4. **Saving from outside is only possible in the applications of KDE with a main window**: they say over D-Bus whether they have changes
   (`windowModified`), and have an action to save. They are not asked to close until then, because they would open their question. The rest, such as
   LibreOffice, GIMP or a browser, have nothing of the kind: “Answer” takes the user to the question of the application itself, and a bar on top stays to
   go on.
5. What asks `systemd` not to shut down (`systemd-inhibit --list`), such as an update that is being installed, is in the list too. Not waiting for it needs
   the password of an administrator, which is asked for while there is still a desktop.
6. “Force to close” sends `SIGTERM` and, after three seconds, `SIGKILL`, to the process that owns the window and to no other.

`merlos-shutdown-service` starts it, and `plasma-shutdown` if it fails: **this cannot be removed**, or a fault in ours would leave no way to shut down.
`logout-screen.sh` puts it in place, and takes effect when you sign in again. **Never try it on the host**: it ends the session. `shutdowntest` has buses
and windows of its own, and `scripts/desktop.sh` opens it in the throwaway session with applications that do not close (`stubbornapp`).
`SHUTDOWNTEST_SHOTS=<folder>` saves a picture of each page.

## Trademarks and licences

- The icons are from Microsoft's Fluent System Icons, under the MIT licence; their notice goes with every copy (`icons/LICENSE`).
- The logo of the Start button, the folders and the wallpapers are our own drawings. The wallpapers with geometry take ideas from those of Plasma and Windows 11
  (triangles, facets, soft light), but no picture of theirs. Nothing from Windows that is not free is included (logo, wallpapers,
  sounds, pointers), and its name is not used.

## Fonts

| Use | Windows 11 | Here | Comes with | Licence |
| --- | --- | --- | --- | --- |
| Interface | Segoe UI Variable, 14 px | Selawik, 10.5 pt (14 px) | `selawik-fonts` package | OFL 1.1 |
| Small text and window title | 12 px | Selawik, 9 pt (12 px) | same | OFL 1.1 |
| Fixed width | Cascadia Mono | Cascadia Mono | Fedora package | OFL 1.1 |
| What Selawik lacks (Greek, Cyrillic, ª, º, arrows…) | — | Noto Sans | Fedora package | OFL 1.1 |

Selawik is from Microsoft, which published it as a free replacement for Segoe UI. It has no italics (the regular one is slanted) and no kerning.

Documents and pages that ask for Segoe UI or Consolas by name get Selawik and Cascadia.

### Licences

Only fonts that can be redistributed are included, and their licence is respected:

- Segoe UI and Consolas **cannot** be included: their licence limits them to Windows.
- Each font is in its own folder with its `LICENSE.txt` and copyright notice, and stays under its own licence, whatever that of the rest of the repository.
- Selawik is a reserved name: the files are those of version 1.01, untouched. If it ever has to be modified (converting its format or subsetting it counts), it
  must have another name and still be OFL.
- The OFL does not allow selling the fonts by themselves, or using the name of Microsoft to promote a modified version.
- `<font>.sha256` holds the checksums of the published files; `scripts/distro.sh` fails if they change or the licence is missing.

## Smoothing like ClearType

- `54-windows-like-fonts.conf`: filtered RGB subpixels, and grid fitting only vertically (`hintslight`). It is read after the user's configuration, which takes
  priority.
- `text-rendering.sh`: with a fractional scale, KDE draws the text of QML in another way, and Qt leaves it in greys if the screen does not say what its subpixels are
  like. The variable fixes it, and is only set if RGB subpixels are chosen in “Fonts” (you notice it when you sign in again).
- `30-text-rendering`: KDE passes the name of the font to GTK, but not the smoothing. This setting puts it in GTK 3 apps; it does not change with “Fonts”.
- GTK 4 apps always draw in greys: they do not support subpixels.
- On BGR, vertical or OLED screens with another layout, change it in “Fonts”.
