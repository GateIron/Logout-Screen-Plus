#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Each string the screen takes from Plasma's own logout screen, with its
# context, is still in Plasma's catalog: one renamed or moved there would
# show in English in every language, and nothing else would notice. In the
# screen's own folders every call also names its catalog: inside Plasma's
# greeter a call without one has none of ours.
#
# Usage: plasmastringstest.py LOCALE_DIR SCREEN_FOLDER... [--settings FOLDER...]

import glob
import os
import re
import struct
import sys

PLASMA_DOMAIN = "plasma_shell_org.kde.plasma.desktop"
# The domain arguments that name Plasma's catalog, and ours.
PLASMA = {"Translation.plasmaDomain", f'"{PLASMA_DOMAIN}"'}
OURS = {"Translation.domain", '"logoutscreenplus"'}
# Where the context and the strings are among each call's arguments.
CALLS = {
    "i18nd": (None, 1, None),
    "i18ndc": (1, 2, None),
    "i18ndp": (None, 1, 2),
    "i18ndcp": (1, 2, 3),
}
CALL = re.compile(r"\b(i18ndcp|i18ndc|i18ndp|i18nd)\(")
DOMAINLESS = re.compile(r"\b(i18ncp|i18nc|i18np|i18n)\(")
STRING = re.compile(r'^"((?:[^"\\]|\\.)*)"$')


def arguments(text, start):
    """The top-level arguments of the call whose '(' is at start, as source text."""
    args, depth, quote, i, begin = [], 0, None, start + 1, start + 1
    while i < len(text):
        c = text[i]
        if quote:
            if c == "\\":
                i += 1
            elif c == quote:
                quote = None
        elif c in "\"'":
            quote = c
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                args.append(text[begin:i].strip())
                return args
            depth -= 1
        elif c == "," and depth == 0:
            args.append(text[begin:i].strip())
            begin = i + 1
        i += 1
    raise ValueError("unterminated call")


def literal(arg):
    match = STRING.match(arg)
    if not match:
        raise ValueError(f"not a string literal: {arg}")
    return re.sub(r"\\(.)", lambda m: {"n": "\n", "t": "\t"}.get(m.group(1), m.group(1)), match.group(1))


def line(path, text, offset):
    return f"{path}:{text.count(chr(10), 0, offset) + 1}"


def borrowed(path, screen, problems):
    """(where, context, text, plural) for each string path takes from Plasma."""
    with open(path, encoding="utf-8") as f:
        text = f.read()
    if screen:
        for match in DOMAINLESS.finditer(text):
            problems.append(f"{line(path, text, match.start())}: {match.group(1)}() names no catalog")
    # A property holding a domain, such as Messages.qml's domain.
    aliases = dict(re.findall(r'\bproperty\s+string\s+(\w+)\s*:\s*("[^"]*"|[\w.]+)', text))
    for match in CALL.finditer(text):
        where = line(path, text, match.start())
        try:
            args = arguments(text, match.end() - 1)
            domain = aliases.get(args[0], args[0])
            if domain in OURS:
                continue
            if domain not in PLASMA:
                raise ValueError(f"cannot tell which catalog {args[0]} names")
            context, msgid, plural = (literal(args[n]) if n is not None else None for n in CALLS[match.group(1)])
        except (ValueError, IndexError) as e:
            problems.append(f"{where}: {e}")
            continue
        yield where, context, msgid, plural


def catalog_keys(path):
    """The original strings in a .mo file, as gettext keys them."""
    with open(path, "rb") as f:
        data = f.read()
    order = "<" if data[:4] == b"\xde\x12\x04\x95" else ">"
    count, originals = struct.unpack(order + "8xII", data[:16])
    keys = set()
    for n in range(count):
        length, offset = struct.unpack(order + "II", data[originals + 8 * n : originals + 8 * n + 8])
        keys.add(data[offset : offset + length].decode("utf-8"))
    return keys


def main():
    locale_dir, rest = sys.argv[1], sys.argv[2:]
    split = rest.index("--settings") if "--settings" in rest else len(rest)
    folders = [(folder, True) for folder in rest[:split]] + [(folder, False) for folder in rest[split + 1 :]]
    catalogs = sorted(glob.glob(os.path.join(locale_dir, "*", "LC_MESSAGES", PLASMA_DOMAIN + ".mo")))
    if not catalogs:
        print(f"FAIL: no {PLASMA_DOMAIN}.mo under {locale_dir}")
        return 1
    # A string is gone when no language has it: a translation not yet done
    # in one language is not a change in Plasma.
    keys = set().union(*(catalog_keys(c) for c in catalogs))

    problems, checked = [], 0
    for folder, screen in folders:
        for path in sorted(glob.glob(os.path.join(folder, "**", "*.qml"), recursive=True)):
            for where, context, msgid, plural in borrowed(path, screen, problems):
                key = (context + "\x04" if context else "") + msgid + ("\x00" + plural if plural else "")
                checked += 1
                if key not in keys:
                    shown = f"({context!r}, {msgid!r})" if context else repr(msgid)
                    problems.append(f"{where}: {shown} is not in Plasma's catalog")
    if checked == 0:
        problems.append("no strings borrowed from Plasma were found")
    for problem in problems:
        print(f"FAIL: {problem}")
    if not problems:
        print(f"PASS: {checked} strings, in {len(catalogs)} languages of {PLASMA_DOMAIN}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
