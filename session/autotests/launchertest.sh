#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The launcher, starting a stub greeter: Plasma's own screen in every case
# where the screen is not known to work or not wanted, the screen otherwise.
set -eu
dir=$1
package=$2
version=$3

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# Stands for Plasma's greeter throughout. It is in the last of the test
# copy's greeter folders, so the launcher also finds it without a service
# file.
stub=$dir/ksmserver-logout-greeter
cat >"$stub" <<STUB
#!/bin/sh
printf '%s %s\\n' "\${PLASMA_DEFAULT_SHELL-unset}" "\$*" >"$dir/ran"
env >"$dir/env"
STUB
chmod +x "$stub"
stub_sha256=$(sha256sum "$stub")
stub_sha256=${stub_sha256%% *}

# result, greeter, greeter_sha256, version
write_verdict() {
    printf 'result=%s\ngreeter=%s\ngreeter_sha256=%s\nversion=%s\nchecked=2026-12-16T00:00:00Z\n' "$@" >"$dir/verdict"
}

# A machine where the screen works: Plasma's service file, the package
# installed, a passing verdict, no settings, nothing in the session.
setup() {
    rm -rf "${dir:?}/share" "${dir:?}/folder1" "${work:?}/home" "${work:?}/config" "${work:?}/xdg"
    [ -x "$stub" ] || mv "$work/stub" "$stub"
    printf '[D-BUS Service]\nName=org.kde.LogoutPrompt\nExec=%s\n' "$stub" >"$dir/org.kde.LogoutPrompt.service"
    screen=$dir/share/plasma/shells/$package
    mkdir -p "$screen/contents/logout" "$work/home" "$work/config" "$work/xdg"
    : >"$screen/metadata.json"
    : >"$screen/contents/logout/Logout.qml"
    write_verdict pass "$stub" "$stub_sha256" "$version"
    data_dirs=$dir/share
    session=
}

failures=0
# name, the PLASMA_DEFAULT_SHELL the greeter should get ("unset": Plasma's
# own screen). $session holds VAR=value words the session exports.
expect() {
    rm -f "$dir/ran" "$dir/env"
    # shellcheck disable=SC2086 # $session is a list of words on purpose
    env -i PATH="$PATH" HOME="$work/home" XDG_DATA_HOME="$work/home/.local/share" XDG_DATA_DIRS="$data_dirs" \
        XDG_CONFIG_HOME="$work/config" XDG_CONFIG_DIRS="$work/xdg" $session \
        sh "$dir/greeter" --windowed 2>"$work/err" || true
    got=$(cat "$dir/ran" 2>/dev/null || echo "greeter not started")
    if [ "$got" = "$2 --windowed" ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1: got \"$got\", expected \"$2 --windowed\"; $(cat "$work/err")"
        failures=$((failures + 1))
    fi
}

setup
expect "the screen works" "$package"

setup
printf '[General]\nUsePlasmaScreen=true\n' >"$work/config/logoutscreenplusrc"
expect "Plasma's screen chosen" unset

setup
printf '[General]\nUsePlasmaScreen=true\n' >"$work/xdg/logoutscreenplusrc"
expect "Plasma's screen chosen machine-wide" unset

setup
write_verdict fail "$stub" "$stub_sha256" "$version"
expect "failed verdict" unset

setup
rm "$dir/verdict"
expect "no verdict" unset

setup
write_verdict pass "$stub" "$(printf '%064d' 0)" "$version"
expect "stale verdict: the greeter changed" unset

setup
write_verdict pass /usr/lib/another-greeter "$stub_sha256" "$version"
expect "stale verdict: another greeter" unset

setup
write_verdict pass "$stub" "$stub_sha256" 0.0.0
expect "stale verdict: another version" unset

setup
rm -r "$screen"
expect "package missing" unset

setup
rm "$screen/contents/logout/Logout.qml"
expect "package without its screen" unset

setup
mkdir -p "$work/home/.local/share/plasma/shells/$package/contents/logout"
cp "$screen/metadata.json" "$work/home/.local/share/plasma/shells/$package/"
cp "$screen/contents/logout/Logout.qml" "$work/home/.local/share/plasma/shells/$package/contents/logout/"
expect "a copy in the home, unchecked, which the greeter would take" unset

setup
printf '[Shell]\nShellPackage=org.example.shell\n' >"$work/config/plasmarc"
expect "ShellPackage in plasmarc" unset

setup
printf '[Shell]\nShellPackage=org.example.shell\n' >"$work/config/plasmashellrc"
expect "ShellPackage in plasmashellrc" unset

setup
session=PLASMA_DEFAULT_SHELL=org.kde.plasma.mobileshell
expect "a session on another shell" org.kde.plasma.mobileshell

setup
session=PLASMA_DEFAULT_SHELL=org.kde.plasma.desktop
expect "a session naming the desktop shell" "$package"

setup
printf '[General]\nUsePlasmaScreen=1\n' >"$work/config/logoutscreenplusrc"
expect "Plasma's screen chosen as 1" unset

setup
printf '[General]\nUsePlasmaScreen=yes\n' >"$work/xdg/logoutscreenplusrc"
expect "Plasma's screen chosen machine-wide as yes" unset

setup
rm "$dir/org.kde.LogoutPrompt.service"
expect "no Plasma service file: the greeter found in its folders" "$package"

setup
printf '[D-BUS Service]\nName=org.kde.LogoutPrompt\nExec=/usr/bin/false\nSystemdService=plasma-ksmserver-logout-greeter.service\n' >"$dir/org.kde.LogoutPrompt.service"
expect "Plasma's service file names another program: the greeter found in its folders" "$package"

setup
rm "$dir/org.kde.LogoutPrompt.service"
mv "$stub" "$work/stub"
mkdir -p "$dir/folder1"
cp "$work/stub" "$dir/folder1/ksmserver-logout-greeter"
expect "the greeter elsewhere than the verdict says: found, with Plasma's screen" unset

setup
printf '[D-BUS Service]\nName=org.kde.LogoutPrompt\nExec= %s --flag\n' "$stub" >"$dir/org.kde.LogoutPrompt.service"
expect "a space after Exec=" "$package"

setup
printf 'result=pass\ngreeter=%s\ngreeter_sha256=%s\nversion=%s' "$stub" "$stub_sha256" "$version" >"$dir/verdict"
expect "a verdict without a final newline" "$package"

setup
mkdir -p "$work/empty"
data_dirs=$work/empty
session="lsp_found=$screen found=$screen"
expect "a found package claimed by the session, outside the search path" unset

setup
printf 'greeter=%s\ngreeter_sha256=%s\nversion=%s\n' "$stub" "$stub_sha256" "$version" >"$dir/verdict"
session="lsp_result=pass result=pass"
expect "a passing result claimed by the session" unset

setup
data_dirs="$dir/sh*re"
expect "a data folder with a glob in its name is not expanded" unset

setup
session="package=org.example.other version=9 reason=none"
expect "the session's own variables of the same names" "$package"
if ! grep -qx 'package=org.example.other' "$dir/env" || ! grep -qx 'version=9' "$dir/env"; then
    echo "FAIL: the greeter got the session's variables changed"
    failures=$((failures + 1))
fi

[ "$failures" -eq 0 ]
