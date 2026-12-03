#!/usr/bin/env python3
"""Start pio with an environment PlatformIO accepts on Windows.

ESP-IDF's idf_tools.py exits when MSYSTEM is set, and Git Bash adds MSYSTEM to
every native child, so only a parent process can keep it away from pio. Piped
pio output also fails under code page 1252 unless Python runs in UTF-8 mode.
"""

import os
import shutil
import subprocess
import sys


def child_env(environ) -> dict[str, str]:
    env = {
        name: value
        for name, value in environ.items()
        if not name.upper().startswith(("MSYS", "MINGW"))
    }
    env["PYTHONUTF8"] = "1"
    env["PYTHONIOENCODING"] = "utf-8"
    return env


def find_pio(environ) -> list[str] | None:
    extensions = [ext for ext in environ.get("PATHEXT", "").split(os.pathsep) if ext]
    for directory in environ.get("PATH", "").split(os.pathsep):
        if not directory:
            continue
        for extension in extensions:
            candidate = os.path.join(directory, "pio" + extension)
            if os.path.isfile(candidate):
                return [candidate]
        candidate = os.path.join(directory, "pio")
        if os.path.isfile(candidate):
            return [shutil.which("bash") or "bash", candidate]
    return None


def main() -> int:
    command = find_pio(os.environ)
    if command is None:
        print("pio_launch: pio not found", file=sys.stderr)
        return 127
    return subprocess.call(command + sys.argv[1:], env=child_env(os.environ))


if __name__ == "__main__":
    sys.exit(main())
