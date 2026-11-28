#!/usr/bin/env python3

# Copyright 2023 David Robillard <d@drobilla.net>
# SPDX-License-Identifier: ISC

"""Generate a C header with a file's contents as a string constant."""

import argparse
import sys


def run(out_file, name, in_bytes):
    """Write the contents of in_file to out_file as a C string constant."""

    out_file.write("static const unsigned char ")
    out_file.write(name)
    out_file.write("[] = {\n  ")

    offset = 0
    for b in in_bytes:
        n = out_file.write(f"0x{b:02X},")
        if n != 5:
            sys.stderr.write(f"error: Wrote {n} bytes for an input byte\n")
            return 1

        offset += 1
        if offset % 13 == 0: # Wrap at column 79
            out_file.write("\n ")

        out_file.write(" ")

    out_file.write("\n};\n")
    return 0


def main():
    """Run the command line tool."""

    parser = argparse.ArgumentParser(
        usage="%(prog)s [option]... file", description=__doc__
    )

    parser.add_argument("file", help="input file")
    parser.add_argument(
        "-n", "--name", type=str, help="name of string constant"
    )
    parser.add_argument(
        "-o", "--output", type=str, help="output to file instead of stdout"
    )

    args = parser.parse_args(sys.argv[1:])
    with open(args.file, "rb") as in_file:
        in_bytes = in_file.read()
        in_bytes += bytes([0])

    if args.name is None:
        args.name = ""
        for c in args.file:
            if c.isalpha() or c.isdigit():
                args.name += c
            else:
                args.name += "_"

    if args.output is None:
        return run(sys.stdout, args.name, in_bytes)

    with open(args.output, "w", encoding="utf-8") as out_file:
        return run(out_file, args.name, in_bytes)


if __name__ == "__main__":
    sys.exit(main())
