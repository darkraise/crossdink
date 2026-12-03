"""Stub tools for the tools/dink script tests.

make_env builds an environment whose PATH holds the given stubs and system
commands only, so no real toolchain program is reachable from a script under
test.
"""

import os
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

# Never a whole system directory on Linux: /usr/bin also holds apt-get, g++
# and, after setup, cmake and ninja. A command a script or a stub body needs
# and that is missing here shows as "command not found" and is added.
LINUX_COMMANDS = [
    "bash", "sh", "env", "git",
    "awk", "basename", "cat", "chmod", "cp", "cut", "date", "diff", "dirname",
    "find", "grep", "head", "id", "ls", "mkdir", "mktemp", "mv", "rm", "rmdir", "sed",
    "sleep", "sort", "tail", "tee", "touch", "tr", "uname", "wc", "xargs",
]


def bash() -> str:
    found = shutil.which("bash")
    if found is None:
        raise RuntimeError("bash not found; on Windows run the tests from Git Bash")
    return found


def _write_stub(path: Path, body: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("#!/usr/bin/env bash\n")
        handle.write(f'printf \'%s\\n\' "$*" >> "$DINK_STUB_DIR/{path.name}.calls"\n')
        handle.write(body.rstrip("\n") + "\n")
    path.chmod(0o755)


def _system_path(directory: Path) -> list[str]:
    if os.name == "nt":
        usr_bin = subprocess.run(
            [bash(), "-c", "cygpath -w /usr/bin"],
            check=True, capture_output=True, text=True,
        ).stdout.strip()
        git_dir = str(Path(shutil.which("git")).parent)
        return list(dict.fromkeys([usr_bin, git_dir]))
    links = Path(str(directory) + "-system")
    links.mkdir()
    for command in LINUX_COMMANDS:
        target = shutil.which(command)
        if target is not None:
            os.symlink(target, links / command)
    return [str(links)]


def make_env(
    stubs: dict[str, str],
    *,
    platform: str = "linux",
    root: str | None = None,
    tools: dict[str, str] | None = None,
) -> tuple[dict, Path]:
    directory = Path(tempfile.mkdtemp(prefix="dink-stubs-"))
    for name, body in stubs.items():
        _write_stub(directory / name, body)
    if "python" not in stubs:
        _write_stub(directory / "python", f'exec "{Path(sys.executable).as_posix()}" "$@"')
    if tools:
        if root is None:
            raise ValueError("tools needs root")
        for name, body in tools.items():
            _write_stub(Path(root) / "tools" / "dink" / name, body)

    env = dict(os.environ)
    env["PATH"] = os.pathsep.join([str(directory), *_system_path(directory)])
    env["DINK_NO_ENV"] = "1"
    env["DINK_PLATFORM"] = platform
    env["DINK_STUB_DIR"] = directory.as_posix()
    if root is not None:
        env["DINK_ROOT"] = root
    else:
        env.pop("DINK_ROOT", None)
    return env, directory


def calls(directory, name: str) -> list[str]:
    record = Path(directory) / f"{name}.calls"
    if not record.exists():
        return []
    return record.read_text(encoding="utf-8").splitlines()


def remove(path) -> None:
    """Delete a temporary tree, read-only git objects included."""

    def retry(function, target, _error):
        os.chmod(target, stat.S_IWRITE)
        function(target)

    for target in (Path(path), Path(str(path) + "-system")):
        if not target.exists():
            continue
        if sys.version_info >= (3, 12):
            shutil.rmtree(target, onexc=retry)
        else:
            shutil.rmtree(target, onerror=retry)
