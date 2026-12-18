<!--
SPDX-FileCopyrightText: 2026 GateIron, LLC
SPDX-License-Identifier: GPL-2.0-or-later
-->

# Logout Screen Plus

A Ctrl+Alt+Del (and other entry points) screen for KDE Plasma 6 that adds consistency and commonly useful options:

1. **One consistent logout screen.** Replaces the logout screen for Ctrl+Alt+Del, Shut Down, Restart and Log Out for a consistent user interface, without getting in the way of the normal behavior of each.
2. **Lock and Switch User.** Adds "Lock" for quick locking of the computer via Ctrl+Alt+Del and pressing "Enter", and "Switch User" right below it, where Windows has it.
3. **Restart to UEFI.** Allows restarting straight into firmware setup for machines that support it.
4. **(Optional) Windows comfort features.** From preferences, turn on "Change Password" and "System Monitor", which is similar to "Task Manager".
5. **Safe install and maintenance.** Self-checks it still works after every Plasma or Qt upgrade. If not, Plasma's default screens will be used until a fix is in place.
6. **Preferences.** A System Settings page: which options appear, the default action, the countdown length, or Plasma's own screen instead. Admins can set and lock defaults for every user.

An independent project, not made or endorsed by KDE.

## Turning it off or removing it

- **For one account:** in System Settings, Session, Logout Screen Plus (or the gear on the screen), untick "Use Logout Screen Plus". Plasma's own screen is back at the next Ctrl+Alt+Del.
- **For every account:** an administrator puts this in `/etc/xdg/logoutscreenplusrc`. The `[$i]` locks it, so that nobody can turn it back on:

  ```ini
  [General]
  UsePlasmaScreen[$i]=true
  ```

- **Removing it:** `sudo pacman -R logout-screen-plus`. Ctrl+Alt+Del goes back to Plasma's screen at once. Each account's settings, in `~/.config/logoutscreenplusrc`, stay behind, as pacman leaves files in home folders alone.

## AI Statement

I use AI where it makes sense, directing it to avoid common AI issues and fixing any that remain.

## License

GNU General Public License, version 2 or (at your option) any later version.
See [LICENSE](LICENSE).

<sub>Copyright © 2026 [GateIron, LLC](https://gateiron.com)</sub>
