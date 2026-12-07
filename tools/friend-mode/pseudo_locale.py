#!/usr/bin/env python3
"""A stretched pseudo-translation of Quest of the Companions' messages.

Reads data/exultmsg.txt and writes an exultmsg.txt for a patch folder
(<PATCH>/exultmsg.txt) with every QotC message (0x1000-0x1FFF) made about
40% longer, as many translations are, and marked at both ends:

    0x1302:Give to %s   ->   0x1302:[Giivee too %s~~]

So in the game:
  - a box too small for a translation cuts off the "]" (or more);
  - a line without brackets is English the code still has, not a message;
  - two messages glued together show as "[...][...]".

Placeholders (%s, %d, %1 to %9, %%) are kept as they are.  Empty messages
stay empty: some groups end at the first empty one.  Only ASCII is used:
the game's fonts have no accents until a translation patches them
(docs/friend-mode/localization.md, "Which font QotC's text uses").

Usage:
    tools/friend-mode/pseudo_locale.py [data/exultmsg.txt] OUT

OUT is a file, or a folder to write exultmsg.txt into.  Point a test
config's <patch> at that folder.
"""

import os
import re
import sys

FIRST, END = 0x1000, 0x2000
STRETCH = 1.4
VOWELS = "aeiouyAEIOUY"
PLACEHOLDER = re.compile(r"%[sd%1-9]")


def stretch_words(text):
    """Doubles the vowels: still readable, about a third longer."""
    return "".join(c + c if c in VOWELS else c for c in text)


def pseudo(text):
    if not text:
        return text
    parts = PLACEHOLDER.split(text)
    holders = PLACEHOLDER.findall(text)
    out = stretch_words(parts[0])
    for holder, part in zip(holders, parts[1:]):
        out += holder + stretch_words(part)
    # Short messages ("On", "Hold") grow most in real translations: pad to
    # at least 40% longer than the English, plus the brackets.
    want = int(len(text) * STRETCH + 0.5)
    if len(out) < want:
        out += "~" * (want - len(out))
    return "[" + out + "]"


def main(argv):
    args = argv[1:]
    if len(args) == 1:
        here = os.path.dirname(os.path.abspath(__file__))
        args.insert(0, os.path.join(here, "..", "..", "data", "exultmsg.txt"))
    if len(args) != 2:
        print(__doc__.strip().split("\n\n")[-2], file=sys.stderr)
        return 2
    source, out = args
    if os.path.isdir(out):
        out = os.path.join(out, "exultmsg.txt")
    line_re = re.compile(r"^0x([0-9A-Fa-f]+):(.*)$")
    lines = ["# Pseudo-translation of QotC's messages (tools/friend-mode/pseudo_locale.py)."]
    count = 0
    with open(source, encoding="latin-1") as src:
        for line in src:
            match = line_re.match(line.rstrip("\r\n"))
            if not match:
                continue
            number = int(match.group(1), 16)
            if FIRST <= number < END:
                lines.append("0x%04X:%s" % (number, pseudo(match.group(2))))
                count += 1
    with open(out, "w", encoding="latin-1", newline="\n") as dst:
        dst.write("\n".join(lines) + "\n")
    print("%d messages -> %s" % (count, out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
