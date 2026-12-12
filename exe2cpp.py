#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
exe2cpp
=======
Pack a Windows EXE into a single C++ launcher source file.

The generated .cpp embeds the original EXE as a byte array. When compiled
(for example with Dev-C++), the resulting program writes the bytes back to
a file and starts that program.

This is NOT a decompiler: the original EXE bytes are preserved as-is and
released at runtime. It is a self-extracting launcher.

Usage
-----
    python exe2cpp.py myapp.exe -o launcher.cpp
    python exe2cpp.py myapp.exe -o launcher.cpp --same-dir --args=-silent

Options
-------
    -o, --output PATH      Output C++ file (default: launcher.cpp)
    --name NAME            Released file name (default: source EXE basename)
    --no-wait              Do not wait for the packed program to exit
    --keep-temp            Keep the released file on disk after exit
    --same-dir             Release next to the launcher EXE instead of %TEMP%
    --args TEXT            Extra arguments passed to the packed program
"""

import argparse
import datetime
import hashlib
import os
import sys

TEMPLATE_REL = os.path.join("src", "launcher.template.cpp")
BYTES_PER_LINE = 16


def c_escape(text):
    """Escape a string so it can live inside a C string literal."""
    return text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")


def build_payload_body(data):
    lines = []
    for i in range(0, len(data), BYTES_PER_LINE):
        chunk = data[i:i + BYTES_PER_LINE]
        lines.append("    " + ", ".join("0x%02X" % b for b in chunk) + ",")
    return "\n".join(lines)


def render(template, data, source_name, target_name, wait_child, keep_temp,
           workdir_mode, extra_args):
    sha256 = hashlib.sha256(data).hexdigest()
    generated = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")

    replacements = {
        "@@SOURCE_FILE@@": source_name,
        "@@SOURCE_SIZE@@": str(len(data)),
        "@@SOURCE_SHA256@@": sha256,
        "@@GENERATED_AT@@": generated,
        "@@PAYLOAD_SIZE@@": str(len(data)),
        "@@TARGET_NAME@@": c_escape(target_name),
        "@@WAIT_CHILD@@": "1" if wait_child else "0",
        "@@KEEP_TEMP@@": "1" if keep_temp else "0",
        "@@WORKDIR_MODE@@": "1" if workdir_mode == "same" else "0",
        "@@EXTRA_ARGS@@": c_escape(extra_args),
        "@@PAYLOAD_BYTES@@": build_payload_body(data),
    }

    out = template
    for key, value in replacements.items():
        out = out.replace(key, value)
    return out, sha256


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Pack a Windows EXE into a single C++ launcher source file."
    )
    parser.add_argument("exe", help="path to the source EXE")
    parser.add_argument("-o", "--output", default="launcher.cpp",
                        help="output C++ file (default: launcher.cpp)")
    parser.add_argument("--name", default=None,
                        help="released file name (default: source EXE basename)")
    parser.add_argument("--no-wait", action="store_true",
                        help="do not wait for the packed program to exit")
    parser.add_argument("--keep-temp", action="store_true",
                        help="keep the released file on disk after exit")
    parser.add_argument("--same-dir", action="store_true",
                        help="release next to the launcher instead of %TEMP%")
    parser.add_argument("--args", default="",
                        help="extra arguments passed to the packed program "
                             "(use --args=-x when it starts with '-')")
    args = parser.parse_args(argv)

    if not os.path.isfile(args.exe):
        print("error: input EXE not found: %s" % args.exe, file=sys.stderr)
        return 1

    target_name = args.name if args.name else os.path.basename(args.exe)
    if not target_name.lower().endswith(".exe"):
        target_name += ".exe"

    template_path = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                 TEMPLATE_REL)
    if not os.path.isfile(template_path):
        print("error: launcher template not found: %s" % template_path,
              file=sys.stderr)
        return 1

    with open(args.exe, "rb") as f:
        data = f.read()
    with open(template_path, "r", encoding="utf-8") as f:
        template = f.read()

    source_name = os.path.basename(args.exe)
    rendered, sha256 = render(
        template, data, source_name, target_name,
        wait_child=not args.no_wait,
        keep_temp=args.keep_temp,
        workdir_mode="same" if args.same_dir else "temp",
        extra_args=args.args,
    )

    with open(args.output, "w", encoding="utf-8", newline="\n") as f:
        f.write(rendered)

    size = len(data)
    print("Packed %s (%d bytes)" % (source_name, size))
    print("SHA256 : %s" % sha256)
    print("Output : %s" % os.path.abspath(args.output))
    print("Released file name: %s" % target_name)
    print("Next: open %s in Dev-C++ and compile." % os.path.basename(args.output))
    return 0


if __name__ == "__main__":
    sys.exit(main())
