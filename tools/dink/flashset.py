#!/usr/bin/env python3
"""Collect the flash set of a finished build into build/dink/firmware/.

Run from the repository top level by tools/dink/build. It starts no program
other than git, copies the four images and writes manifest.json last.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

PIO_ENV = "metalio_eink4_plus"
OUT = Path("build/dink/firmware")
RECORD = "docs/upstream-hooks.md"
ENTRY = struct.Struct("<2sBBII16sI")
ENTRY_MAGIC = b"\xaa\x50"
APP, FACTORY, OTA_0 = 0x00, 0x00, 0x10


def fail(message: str):
    sys.exit(f"flashset: {message}")


def load_json(path: str, opener: str):
    text = Path(path).read_text(encoding="utf-8")
    try:
        return json.loads(text)
    except json.JSONDecodeError:
        # pio may print notices before the document.
        match = re.search(rf"^\{opener}", text, re.MULTILINE)
        if match is None:
            fail(f"{path} holds no JSON document")
        return json.loads(text[match.start():])


def git(*arguments: str) -> str:
    result = subprocess.run(["git", *arguments], capture_output=True, text=True, encoding="utf-8")
    if result.returncode != 0:
        fail(f"git {' '.join(arguments)} failed: {result.stderr.strip()}")
    return result.stdout.strip()


def metadata_images(metadata: dict) -> dict[str, tuple[int, Path]]:
    found = {}
    for image in metadata.get("extra", {}).get("flash_images", []):
        path = Path(image["path"])
        found[path.name] = (int(image["offset"], 16), path)
    for name in ("bootloader.bin", "partitions.bin", "boot_app0.bin"):
        if name not in found:
            fail(f"the metadata has no flash image named {name}")
    return found


def ota_0_partition(table: bytes) -> tuple[int, int]:
    apps = []
    for position in range(0, len(table) - ENTRY.size + 1, ENTRY.size):
        magic, kind, subtype, offset, size, _label, _flags = ENTRY.unpack_from(table, position)
        if magic != ENTRY_MAGIC:
            break
        if kind == APP:
            apps.append((subtype, offset, size))
    if any(subtype == FACTORY for subtype, _, _ in apps):
        fail("unexpected partition layout: the table holds a factory app partition")
    ota_0 = [(offset, size) for subtype, offset, size in apps if subtype == OTA_0]
    if len(ota_0) != 1:
        fail(f"unexpected partition layout: {len(ota_0)} ota_0 partitions, expected 1")
    return ota_0[0]


def application(metadata: dict, partitions: Path) -> tuple[int, Path]:
    prog_path = metadata.get("prog_path")
    if not prog_path:
        fail("the metadata has no prog_path")
    image = Path(prog_path).with_suffix(".bin")
    for path in (image, partitions):
        if not path.is_file():
            fail(f"the build did not write {path}")
    offset, size = ota_0_partition(partitions.read_bytes())
    data = image.read_bytes()
    if len(data) > size:
        fail(f"{image.name} is {len(data)} bytes, larger than its ota_0 partition of {size}")
    factory = image.with_name("firmware.factory.bin")
    if not factory.is_file():
        fail(f"the build did not write {factory}")
    with open(factory, "rb") as handle:
        handle.seek(offset)
        if handle.read(len(data)) != data:
            fail(f"{image.name} differs from {factory.name} at offset {offset:#x}")
    return offset, image


def package_version(image: Path) -> str:
    for folder in image.parents:
        package = folder / "package.json"
        if package.is_file():
            version = json.loads(package.read_text(encoding="utf-8")).get("version")
            if version:
                return version
            fail(f"{package} has no version")
    fail(f"no package.json above the prebuilt image {image}")


def board_file(core_dir: str, board: str) -> dict:
    platforms = Path(core_dir) / "platforms"
    found = sorted(platforms.glob(f"*/boards/{board}.json"))
    if len(found) != 1:
        folders = ", ".join(path.parents[1].name for path in found) or "none"
        fail(f"the board file {board}.json must be in one folder of {platforms}; found: {folders}")
    return json.loads(found[0].read_text(encoding="utf-8"))


def megahertz(value: str) -> str:
    text = str(value).rstrip("L")
    if not text.isdigit() or int(text) % 1_000_000:
        fail(f"flash frequency {value} is not a whole number of megahertz")
    return f"{int(text) // 1_000_000}m"


FLASH_MODES = {0: "qio", 1: "qout", 2: "dio", 3: "dout"}


def image_flash_mode(path: Path) -> str:
    """The mode in the ESP image header, which is what the build really produced.

    The platform rewrites a configured qio to dio for some images, so the
    configuration cannot answer for the set.
    """
    if not path.is_file():
        fail(f"the build did not write {path}")
    with open(path, "rb") as handle:
        header = handle.read(4)
    if len(header) < 4 or header[0] != 0xE9:
        fail(f"{path} is not an ESP image")
    if header[2] not in FLASH_MODES:
        fail(f"{path} has unknown flash mode byte {header[2]:#04x}")
    return FLASH_MODES[header[2]]


def flash_and_platform(config: list, core_dir: str, bootloader: Path) -> tuple[dict, str]:
    sections = {name: dict(options) for name, options in config}
    section = sections.get(f"env:{PIO_ENV}")
    if section is None:
        fail(f"the configuration has no section env:{PIO_ENV}")

    match = re.search(r"/releases/download/([^/]+)/", section.get("platform") or "")
    if match is None:
        fail("no platform value with a /releases/download/<tag>/ component in the configuration")

    board = None

    def setting(name: str, option: str, group: str, key: str) -> str:
        nonlocal board
        value = section.get(option)
        if value is None:
            if board is None:
                if not section.get("board"):
                    fail("the configuration names no board")
                board = board_file(core_dir, section["board"])
            value = board.get(group, {}).get(key)
        if value is None:
            fail(f"no flash {name}: neither {option} nor the board file's {group}.{key} is set")
        return value

    flash = {
        "mode": image_flash_mode(bootloader),
        "freq": megahertz(setting("frequency", "board_build.f_flash", "build", "f_flash")),
        "size": setting("size", "board_upload.flash_size", "upload", "flash_size"),
    }
    return flash, match.group(1)


def recorded_upstream() -> str:
    match = re.search(r"^upstream:\s*([0-9a-f]{40})\s*$", git("show", f":{RECORD}"), re.MULTILINE)
    if match is None:
        fail(f"the staged {RECORD} has no upstream: line")
    return match.group(1)


def setup_tools(path: str) -> dict[str, str]:
    lines = Path(path).read_text(encoding="utf-8").splitlines()
    return dict(match.groups() for match in (re.fullmatch(r"setup: (\S+) (\S+) ok", line) for line in lines) if match)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for option in ("--metadata", "--config", "--core-dir", "--setup-log"):
        parser.add_argument(option, required=True)
    options = parser.parse_args()

    metadata = load_json(options.metadata, "{").get(PIO_ENV)
    if metadata is None:
        fail(f"the metadata has no key {PIO_ENV}")
    images = metadata_images(metadata)
    images["firmware.bin"] = application(metadata, images["partitions.bin"][1])
    flash, platform = flash_and_platform(
        load_json(options.config, "["), options.core_dir, images["bootloader.bin"][1]
    )

    OUT.mkdir(parents=True, exist_ok=True)
    entries = []
    for name, (offset, source) in sorted(images.items(), key=lambda item: item[1][0]):
        if not source.is_file():
            fail(f"the image {source} does not exist")
        prebuilt = name == "boot_app0.bin"
        shutil.copyfile(source, OUT / name)
        entries.append({
            "name": name,
            "offset": f"{offset:#x}",
            "sha256": hashlib.sha256((OUT / name).read_bytes()).hexdigest(),
            "prebuilt": prebuilt,
            "package_version": package_version(source) if prebuilt else None,
        })

    manifest = {
        "images": entries,
        "flash": flash,
        "commits": {
            "crossdink": git("rev-parse", "HEAD"),
            "upstream": recorded_upstream(),
            "sdk": git("-C", "freeink-sdk", "rev-parse", "HEAD"),
        },
        "platform": platform,
        "tools": setup_tools(options.setup_log),
    }
    temporary = OUT / "manifest.json.tmp"
    with open(temporary, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(manifest, handle, indent=2)
        handle.write("\n")
    os.replace(temporary, OUT / "manifest.json")


if __name__ == "__main__":
    main()
