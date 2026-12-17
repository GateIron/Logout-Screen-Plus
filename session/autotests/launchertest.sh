#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The launcher with the choice helper, starting a stub greeter: Plasma's
# own screen in every case where the screen is not known to work or not
# wanted, or the helper cannot say; the screen otherwise.
set -eu
dir=$1
package=$2
version=$3

work=$(mktemp -d)
# Cases move the stub greeter and the helper aside; they go back before the
# folder goes.
restore() {
    if [ -e "$work/stub" ]; then mv "$work/stub" "$stub"; fi
    if [ -e "$work/choose" ]; then mv -f "$work/choose" "$dir/choose"; fi
}
trap 'restore; rm -rf "$work"' EXIT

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
    restore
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

setup
mv "$dir/choose" "$work/choose"
expect "no choice helper: the greeter from its folders, Plasma's screen" unset

setup
mv "$dir/choose" "$work/choose"
printf '#!/bin/sh\nprintf "%%s\\nuse\\n" /usr/bin/false\n' >"$dir/choose"
chmod +x "$dir/choose"
expect "a helper naming another program: Plasma's screen" unset

setup
mv "$dir/choose" "$work/choose"
printf '#!/bin/sh\nexit 3\n' >"$dir/choose"
chmod +x "$dir/choose"
expect "a helper that fails: Plasma's screen" unset

# A helper that answers "use" for the stub greeter, then does $1.
fake_helper() {
    mv "$dir/choose" "$work/choose"
    printf '#!/bin/sh\nprintf "%%s\\nuse\\n" %s\n%s\n' "$stub" "$1" >"$dir/choose"
    chmod +x "$dir/choose"
}

# name, expected: as expect, and within the launcher's limit on the helper
# (1 s, then 1 more to kill it).
expect_bounded() {
    start=$(date +%s)
    expect "$1" "$2"
    if [ $(($(date +%s) - start)) -gt 3 ]; then
        echo "FAIL: $1: took $(($(date +%s) - start)) s"
        failures=$((failures + 1))
    fi
}

setup
fake_helper 'exec sleep 30'
expect_bounded "a helper that hangs: Plasma's screen" unset
if ! grep -q 'no answer within 1 s' "$work/err"; then
    echo "FAIL: a helper that hangs: not logged as such: $(cat "$work/err")"
    failures=$((failures + 1))
fi

setup
# Its answer stands: the launcher reads a file, so the child cannot hold it up.
fake_helper "sleep 30 & echo \$! >$work/child"
expect_bounded "a helper that answers and leaves a child holding its output" "$package"
kill "$(cat "$work/child")"

setup
fake_helper 'kill -SEGV $$'
expect "a helper that answers, then crashes" unset

setup
fake_helper 'exit 3'
expect "a helper that answers, then fails" unset

setup
fake_helper "printf '%0500d\\n' 0"
expect "a helper with a long last line" "$package"

setup
mv "$dir/choose" "$work/choose"
printf '#!/bin/sh\nprintf "%%s\\n%%0500d\\n" %s 0\n' "$stub" >"$dir/choose"
chmod +x "$dir/choose"
expect "a helper with a long reason: logged cut short" unset
if [ "$(sed -n 's/.*own screen: //p' "$work/err" | tr -d '\n' | wc -c)" -gt 200 ]; then
    echo "FAIL: a long reason logged whole"
    failures=$((failures + 1))
fi

setup
mv "$dir/choose" "$work/choose"
mv "$stub" "$work/stub"
rm -f "$dir/ran"
status=0
env -i PATH="$PATH" HOME="$work/home" sh "$dir/greeter" 2>"$work/err" || status=$?
if [ "$status" -eq 127 ] && [ ! -e "$dir/ran" ] && grep -q 'no logout greeter found' "$work/err"; then
    echo "PASS: no greeter anywhere: reported, exit 127"
else
    echo "FAIL: no greeter anywhere: exit $status; $(cat "$work/err")"
    failures=$((failures + 1))
fi

[ "$failures" -eq 0 ]
