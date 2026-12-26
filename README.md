<!--
SPDX-FileCopyrightText: 2026 GateIron, LLC
SPDX-License-Identifier: GPL-2.0-or-later
-->

# Logout Screen Plus

One logout screen for KDE Plasma 6, with Lock, Switch User and Restart to UEFI, for Ctrl+Alt+Del and every other way in.

1. **A consistent UI.** The same screen for Ctrl+Alt+Del, Shut Down, Restart and Log Out, each still doing what it did.
2. **Adds Lock (or Switch User).** A GUI option for those who prefer it.
3. **Restart to UEFI.** Easy boot to UEFI for machines that support it.
4. **Optional Additional Features.** "Change Password" and "System Monitor" (similar to Task Manager), for those used to having them.
5. **Safe install and maintenance.** Verifies itself after every Plasma or Qt update. On failure, reverts to default behavior until a fix is available.
6. **Settings.** Has a System Settings page to control all options.

<br>
<table>
  <tr><th colspan="3">Three layout options. Side by Side (center here) is the default.</th></tr>
  <tr>
    <td><img src="screenshots/windows-inspired.png" alt="Windows Inspired"></td>
    <td><img src="screenshots/side-by-side.png" alt="Side by Side"></td>
    <td><img src="screenshots/cachyos-inspired.png" alt="CachyOS Inspired"></td>
  </tr>
</table>
<br>

An independent project, not made or endorsed by KDE.

## Requirements

- Arch Linux or a distribution built on it, such as CachyOS, EndeavourOS or Manjaro. Specifically requires pacman for self verification checks.
- Plasma 6.8 or later, with Qt 6.11 or later.

## Installing
After a brief Beta phase, I hope to have this in the AUR for install via paru. Until then, this line downloads the latest [release](https://github.com/GateIron/Logout-Screen-Plus/releases) and installs it; run it again to update:

```sh
cd "$(mktemp -d)" && curl -fLO https://github.com/GateIron/Logout-Screen-Plus/releases/latest/download/logout-screen-plus.pkg.tar.zst && sudo pacman -U logout-screen-plus.pkg.tar.zst
```

Restart the computer. The screen is used from the next session on.

Releases are signed with the GateIron release key, [`keys/gateiron-release.asc`](keys/gateiron-release.asc), fingerprint `A4AF 4B18 3171 151D CACE  CD64 ABAD 5DE9 E09E 9D42`. To check a downloaded package, in its folder:

```sh
curl -fLO https://github.com/GateIron/Logout-Screen-Plus/releases/latest/download/logout-screen-plus.pkg.tar.zst.sig
curl -fsSL https://raw.githubusercontent.com/GateIron/Logout-Screen-Plus/main/keys/gateiron-release.asc | gpg --dearmor > gateiron.gpg
gpgv --keyring ./gateiron.gpg logout-screen-plus.pkg.tar.zst.sig logout-screen-plus.pkg.tar.zst
```

Or build the package from source, from the latest commit:

```sh
sudo pacman -S --needed git base-devel
cd "$(mktemp -d)"
git clone https://github.com/GateIron/Logout-Screen-Plus
cp Logout-Screen-Plus/ci/arch/PKGBUILD Logout-Screen-Plus/ci/arch/logout-screen-plus.install .
git -C Logout-Screen-Plus archive --format=tar --prefix=logout-screen-plus/ -o ../logout-screen-plus.tar HEAD
makepkg -si
```

## How it works

- A D-Bus service file, found first through a file in `environment.d`, starts Logout Screen Plus's launcher in place of Plasma's logout greeter.
- The launcher starts Plasma's own greeter, with this screen if the last check passed. Any error or a delay will revert to Plasma's default screen.
- After every update to Plasma, Qt or anything else the screen is built on, a pacman hook checks the screen with the installed greeter and records the result.

## When Plasma's default screen shows instead

The settings page should say what failed at the top. The session's journal can provide more detail via:

```sh
journalctl --user -b -g logout-screen-plus
```

## Disable or Uninstall

- **For one account:** From the gear icon on screen, go to settings. Disable it there to return to Plasma's default.
- **Remove for all accounts:** `sudo pacman -R logout-screen-plus`. Pacman doesn't remove files in user's home folders, so manually remove `~/.config/logoutscreenplusrc` to fully clean it off.

## AI Statement

I use AI where it makes sense, directing it to avoid common AI issues and fixing any that remain.

## License

GNU General Public License, version 2 or (at your option) any later version.
See [LICENSE](LICENSE).

<sub>Copyright © 2026 [GateIron, LLC](https://gateiron.com)</sub>
