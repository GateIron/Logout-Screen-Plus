<!--
SPDX-FileCopyrightText: 2026 GateIron, LLC
SPDX-License-Identifier: GPL-2.0-or-later
-->

# Logout Screen Plus

One logout screen for KDE Plasma 6, with Lock, Switch User and Restart to UEFI, for Ctrl+Alt+Del and every other way in.

1. **One consistent logout screen.** The same screen for Ctrl+Alt+Del, Shut Down, Restart and Log Out, each still doing what it did.
2. **Lock and Switch User.** Ctrl+Alt+Del then Enter locks the computer; Switch User is right below Lock, where Windows has it.
3. **Restart to UEFI.** Straight into the firmware settings, on machines that support it.
4. **(Optional) Windows comfort features.** "Change Password" and "System Monitor", which is like Task Manager, turned on in the settings.
5. **Safe install and maintenance.** Checks itself after every Plasma or Qt update. If it no longer works, Plasma's default screen is used until a fix is out.
6. **Settings.** A System Settings page: the layout, the optional actions shown, what Ctrl+Alt+Del selects, the countdown, or Plasma's default screen instead. Administrators can set and lock them for every user.

| Windows Inspired | Side by Side | CachyOS Inspired |
|---|---|---|
| ![Windows Inspired](screenshots/windows-inspired.png) | ![Side by Side](screenshots/side-by-side.png) | ![CachyOS Inspired](screenshots/cachyos-inspired.png) |

An independent project, not made or endorsed by KDE.

## Requirements

- Arch Linux or a distribution built on it, such as CachyOS, EndeavourOS or Manjaro. The check after each update runs from a pacman hook; without one, the screen never comes on.
- Plasma 6.8 or later, with Qt 6.11 or later.

## Installing

From a [release](https://github.com/HumanJHawkins/Logout-Screen-Plus/releases), download the package, then:

```sh
sudo pacman -U logout-screen-plus-*.pkg.tar.zst
```

Restart the computer. The screen is used from the next session on.

Or build the package from source:

```sh
git clone https://github.com/HumanJHawkins/Logout-Screen-Plus
cd Logout-Screen-Plus
work=$(mktemp -d)
cp ci/arch/PKGBUILD ci/arch/logout-screen-plus.install "$work"
git archive --format=tar --prefix=logout-screen-plus/ -o "$work/logout-screen-plus.tar" HEAD
cd "$work" && makepkg -si
```

## How it works

- A D-Bus service file, found first through a file in `environment.d`, starts Logout Screen Plus's launcher in place of Plasma's logout greeter.
- The launcher starts Plasma's own greeter, with this screen only if the last check passed; anything else, an error or a delay included, gives Plasma's default screen.
- After every update to Plasma, Qt or anything else the screen is built on, a pacman hook checks the screen with the installed greeter and records the result.

## When Plasma's default screen shows instead

The settings page says why at the top. The session's journal also has a line for each time it happens:

```sh
journalctl --user -b -g logout-screen-plus
```

## Turning it off or removing it

- **For one account:** in System Settings, Session, Logout Screen Plus (or the gear on the screen), untick "Use Logout Screen Plus". Plasma's default screen is back at the next Ctrl+Alt+Del.
- **For every account:** an administrator puts this in `/etc/xdg/logoutscreenplusrc`. The `[$i]` locks it, so that nobody can turn it back on:

  ```ini
  [General]
  UsePlasmaScreen[$i]=true
  ```

- **Removing it:** `sudo pacman -R logout-screen-plus`. Ctrl+Alt+Del goes back to Plasma's default screen at once. Each account's settings, in `~/.config/logoutscreenplusrc`, stay behind, as pacman leaves files in home folders alone.

## AI Statement

I use AI where it makes sense, directing it to avoid common AI issues and fixing any that remain.

## License

GNU General Public License, version 2 or (at your option) any later version.
See [LICENSE](LICENSE).

<sub>Copyright © 2026 [GateIron, LLC](https://gateiron.com)</sub>
