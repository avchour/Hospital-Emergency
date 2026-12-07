#!/usr/bin/env python3
import json
import os
import shlex
import subprocess


def generate():
    root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    env = os.environ.copy()

    if os.name == "nt":
        qt_mingw_bin = r"C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.0\mingw_64\bin"
        env["PATH"] = qt_mingw_bin + os.pathsep + env.get("PATH", "")
        make_cmd = [r"C:\Qt\Tools\mingw1510_64\bin\mingw32-make.exe", "-f", "Makefile.Release", "-B", "-n"]
    else:
        make_cmd = ["make", "-B", "-n"]

    result = subprocess.run(
        make_cmd,
        cwd=root_dir,
        env=env,
        capture_output=True,
        text=True,
        check=True
    )

    entries = []
    seen = set()

    for line in result.stdout.splitlines():
        line = line.strip()
        if not line.startswith("g++ -c"):
            continue

        args = shlex.split(line, posix=(os.name != "nt"))
        try:
            o_idx = args.index("-o")
            output_file = args[o_idx + 1]
            source_file = args[o_idx + 2]
        except (ValueError, IndexError):
            continue

        abs_source = os.path.abspath(os.path.join(root_dir, source_file))
        if abs_source in seen:
            continue
        seen.add(abs_source)

        entries.append({
            "directory": root_dir,
            "command": line,
            "file": abs_source,
            "output": output_file
        })

    output_path = os.path.join(root_dir, "compile_commands.json")
    with open(output_path, "w", encoding="utf-8") as f:
        json.dump(entries, f, indent=2)

    print(f"Generated {output_path} with {len(entries)} translation units.")


if __name__ == "__main__":
    generate()
