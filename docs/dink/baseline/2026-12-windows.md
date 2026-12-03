# Windows baseline, December 2026

Measured on 2026-12-03 on Windows 11 Pro (10.0.26300), from Git Bash.

## Commit measured

- crossdink: `61859eea3b01bfb1308d533e3e99c1487876d2af` (branch `feat/crossdink`, the merge of upstream)
- upstream: `11825be452eb9ec1eab789a0d138104d76d1966c` (`crosspoint-reader/crosspoint-reader`, branch `feat-metalio-eink4plus`)
- sdk: `4af0c3c11a47a49537c9d03564df2cc20235c7c0` (`freeink-sdk` gitlink at the upstream tip)
- pre-merge-main: `ce2dd027e1a88fd07881bd1d75b30a2d4aad2d8b`

## Nested SDK submodule URLs

No URL in `freeink-sdk/.gitmodules` is relative. Both are absolute HTTPS URLs:

- `libs/assets/Icons/lucide`: `https://github.com/lucide-icons/lucide`
- `libs/display/epdiy`: `https://github.com/Free-Ink/epdiy.git` (branch `esp32s31`)

## Toolchain install

Every command was run by hand on 2026-12-03, in this order. Nothing from the toolchain was installed beforehand.

| # | Command | Result |
|---|---|---|
| 1 | `winget install -e --id Python.Python.3.13 --scope user --accept-package-agreements --accept-source-agreements --disable-interactivity` | Python 3.13.17 (`py -3.13 --version`) |
| 2 | `winget install -e --id MSYS2.MSYS2 --accept-package-agreements --accept-source-agreements --disable-interactivity` | MSYS2 installer 20260927, at `C:\msys64` |
| 3 | In an MSYS2 UCRT64 shell (`MSYSTEM=UCRT64 C:\msys64\usr\bin\bash.exe -lc`, started from PowerShell): `pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-expat mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja` | gcc 16.2.0-4, zlib 1.3.2-2, expat 2.8.5-1, cmake 4.4.3-3, ninja 1.13.2-1 |
| 4 | `py -3.13 -m venv .venv` | `.venv` on Python 3.13.17 |
| 5 | `.venv/Scripts/python.exe -m pip install --upgrade "https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.2.0.zip"` | `pio --version`: PlatformIO Core, version 6.2.0 |
| 6 | `.venv/Scripts/python.exe -m pip install -U "littlefs-python>=0.16.0" "fatfs-ng>=0.1.14" "pyyaml>=6.0.2" "rich-click>=1.8.6" "zopfli>=0.2.2" "intelhex>=2.3.0" "rich>=14.0.0" "urllib3<2" "cryptography>=45.0.3" "certifi>=2025.8.3" "ecdsa>=0.19.1" "bitstring>=4.3.1" "reedsolo>=1.5.3,<1.8" "esp-idf-size>=2.0.0" "esp-coredump>=1.14.0"` (the list in upstream's `ci.yml`) | versions in the `.venv` freeze below |
| 7 | `.venv/Scripts/python.exe -m pip install "clang-format==21.*" uv` | clang-format 21.1.8, uv 0.13.12 |
| 8 | With `.venv/Scripts` first on `PATH`, through the launcher described below: `pio pkg install -e metalio_eink4_plus` | platform `espressif32 @ 61.4.0+develop` from the `61.04.00-RC1` archive; packages in the list below |
| 9 | `uv pip install --python ~/.platformio/penv/Scripts/python.exe "pioarduino==6.2.0"` | replaced `pioarduino==6.2.0.post1`; `~/.platformio/penv/Scripts/pio.exe --version`: PlatformIO Core, version 6.2.0 |

### Two Windows findings a script must handle

1. **`MSYSTEM` must not reach PlatformIO.** ESP-IDF's `idf_tools.py` (in `~/.platformio/packages/tool-esp_install/tools/`), which the platform runs during `pio pkg install` and builds, exits with `ERROR: MSys/Mingw is not supported` whenever the environment variable `MSYSTEM` exists. Git Bash's runtime adds `MSYSTEM=MINGW64` to every native program it starts, so `env -u MSYSTEM pio ...` does not remove it. The first `pio pkg install` from Git Bash exited 0 but left the toolchain, gdb, esptool and cppcheck packages uninstalled. The working form starts `pio` from a parent process that removes every `MSYS*` and `MINGW*` variable from the child's environment (a Python `subprocess.call(..., env=...)`); the command line itself is unchanged.
2. **PlatformIO's output needs UTF-8.** With output piped or redirected, `pio pkg list` died with `UnicodeEncodeError: 'charmap' codec can't encode characters` (code page 1252). `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` fix it.

Also: `~/.platformio/penv` has no `pip`; it is managed with `uv pip ... --python <penv python>`.

Every `pio` command in this file was run through that launcher with those two variables set.

## `pip freeze` of `.venv`

```
ajsonrpc==1.2.0
anyio==4.16.0
bitstring==5.0.0
bottle==0.13.5
certifi==2026.11.20
cffi==2.1.1
charset-normalizer==3.5.3
clang-format==21.1.8
click==8.3.3
colorama==0.4.6
construct==2.10.70
cryptography==51.0.0
ecdsa==0.19.2
esp-coredump==1.18.1
esp-idf-size==2.4.0
esp-pylib==1.2.1
esptool==5.7.0
fatfs-ng==0.1.16
h11==0.16.0
idna==3.20
intelhex==2.3.0
littlefs-python==0.19.1
markdown-it-py==4.3.0
marshmallow==3.26.2
mdurl==0.1.2
packaging==26.4
pioarduino @ https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.2.0.zip#sha256=e6e6e10163cd03b3a4e594a57620f5d774a71afc297af9bd2d8eaa34f18f1b3b
pycparser==3.12
pyelftools==0.33
pygdbmi==0.11.0.0
Pygments==2.21.0
pyserial==3.5
PyYAML==6.0.4
reedsolo==1.7.0
requests==2.34.2
rich==15.0.0
rich-click==1.9.9
semantic-version==2.10.0
six==1.17.0
starlette==0.52.1
tabulate==0.10.0
tibs==2.0.2
typing_extensions==4.16.0
urllib3==1.26.20
uv==0.13.12
uvicorn==0.42.0
websockets==17.4
wsproto==1.3.2
zopfli==0.4.3
```

## `pip freeze` of `~/.platformio/penv`

```
ajsonrpc==1.2.0
anyio==4.16.0
bitstring==5.0.0
bottle==0.13.5
certifi==2026.11.20
cffi==2.1.1
charset-normalizer==3.5.3
click==8.3.3
colorama==0.4.6
construct==2.10.70
cryptography==51.0.0
ecdsa==0.19.2
esp-coredump==1.18.1
esp-idf-size==2.4.0
esp-pylib==1.2.1
esptool==5.7.0
fatfs-ng==0.1.16
h11==0.16.0
idna==3.20
intelhex==2.3.0
littlefs-python==0.19.1
markdown-it-py==4.3.0
marshmallow==3.26.2
mdurl==0.1.2
packaging==26.4
pioarduino==6.2.0
pycparser==3.12
pyelftools==0.33
pygdbmi==0.11.0.0
pygments==2.21.0
pyserial==3.5
pyyaml==6.0.4
reedsolo==1.7.0
requests==2.34.2
rich==15.0.0
rich-click==1.9.9
semantic-version==2.10.0
six==1.17.0
starlette==0.52.1
tabulate==0.10.0
tibs==2.0.2
typing-extensions==4.16.0
urllib3==2.8.0
uv==0.13.12
uvicorn==0.42.0
websockets==17.4
wsproto==1.3.2
zopfli==0.4.3
```

## `pio pkg list -e metalio_eink4_plus`

```
Platform espressif32 @ 61.4.0+develop (required: https://github.com/pioarduino/platform-espressif32/releases/download/61.04.00-RC1/platform-espressif32.zip)
├── contrib-piohome @ 3.4.4 (required: ~\.platformio\packages\contrib-piohome)
├── framework-arduinoespressif32 @ 4.0.0 (required: https://github.com/espressif/arduino-esp32/releases/download/4.0.0-RC1/esp32-core-4.0.0-RC1.tar.xz)
├── framework-arduinoespressif32-libs @ 6.1.0+sha.94639ab7251 (required: https://github.com/espressif/arduino-esp32/releases/download/4.0.0-RC1/esp32-core-4.0.0-RC1-libs.tar.xz)
├── tool-cppcheck @ 2.20.1 (required: https://github.com/pioarduino/registry/releases/download/0.0.1/cppcheck-v2.20.1.zip)
├── tool-riscv32-esp-elf-gdb @ 17.1.0+20260402 (required: https://github.com/pioarduino/registry/releases/download/0.0.1/riscv32-esp-gdb-17.1_20260402.zip)
└── toolchain-riscv32-esp @ 15.2.0+20251204 (required: https://github.com/pioarduino/registry/releases/download/0.0.1/riscv32-esp-elf-15.2.0_20251204.zip)

Libraries
├── AnimatedGIF @ 2.2.0+sha.67cfaca (required: git+https://github.com/bitbank2/AnimatedGIF.git#67cfacafe12ef4926c7713342c57d2a4af040e5e)
├── Arduino-wolfSSL @ 5.7.2 (required: wolfssl/Arduino-wolfSSL @ 5.7.2)
├── ArduinoJson @ 7.4.2 (required: bblanchon/ArduinoJson @ 7.4.2)
├── BatteryMonitor @ 2.0.0 (required: symlink://freeink-sdk/libs/hardware/BatteryMonitor)
├── BleKeyboardHost @ 1.0.0 (required: symlink://freeink-sdk/libs/network/BleKeyboardHost)
├── BoardConfig @ 2.0.0 (required: symlink://freeink-sdk/libs/hardware/BoardConfig)
├── CatalogList @ 1.0.0 (required: symlink://freeink-sdk/libs/network/CatalogList)
│   └── JsonSax @ 1.0.0 (required: JsonSax @ *)
├── ContentProtection @ 0.1.0 (required: symlink://freeink-sdk/libs/book/ContentProtection)
├── EInkDisplay @ 2.0.0 (required: symlink://freeink-sdk/libs/display/FreeInkDisplay)
├── FreeInkFont @ 0.1.0 (required: symlink://freeink-sdk/libs/font/FreeInkFont)
├── FreeInkUI @ 0.1.0 (required: symlink://freeink-sdk/libs/ui/FreeInkUI)
├── FrontlightManager @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/FrontlightManager)
├── HapticManager @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/HapticManager)
├── Icons @ 1.0.0 (required: symlink://freeink-sdk/libs/assets/Icons)
├── Imu @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/Imu)
├── InputManager @ 2.0.0 (required: symlink://freeink-sdk/libs/hardware/InputManager)
├── JPEGDEC @ 1.2.7+sha.8628297 (required: git+https://github.com/bitbank2/JPEGDEC.git#86282979224c8a32fd51e091ed5a35b0c699a52b)
├── MemoryManager @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/MemoryManager)
├── MetalioPlusBoard @ 0.1.0 (required: symlink://freeink-sdk/libs/hardware/MetalioPlusBoard)
├── NimBLE-Arduino @ 2.5.1 (required: h2zero/NimBLE-Arduino @ 2.5.1)
├── Opds @ 1.0.0 (required: symlink://freeink-sdk/libs/network/Opds)
│   └── SecureNet @ 1.0.0 (required: SecureNet @ *)
├── PNGdec @ 1.1.6 (required: bitbank2/PNGdec @ 1.1.6)
├── PowerManager @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/PowerManager)
├── QRCode @ 0.0.1 (required: ricmoo/QRCode @ 0.0.1)
├── Rtc @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/Rtc)
├── SDCardManager @ 2.0.0 (required: symlink://freeink-sdk/libs/hardware/SDCardManager)
│   └── SdFat @ 2.3.1 (required: greiman/SdFat @ ^2.3.1)
├── UsbMassStorage @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/UsbMassStorage)
├── WebSockets @ 2.7.3 (required: links2004/WebSockets @ 2.7.3)
├── XteinkDetect @ 1.0.0 (required: symlink://freeink-sdk/libs/hardware/XteinkDetect)
└── epdiy @ 2.1.3 (required: symlink://freeink-sdk/libs/display/epdiy)
```

## Firmware build

- Command: `pio run -e metalio_eink4_plus`, no device connected, first build after a fresh package install.
- Result: **pass**, exit 0, 708 s (PlatformIO reports 00:11:46.867).
- `.pio/build/metalio_eink4_plus/firmware.bin`: 6,352,960 bytes. RAM 37.4% (122,608 of 327,680 bytes), flash 96.7% (6,334,540 of 6,553,600 bytes).
- The build also wrote `bootloader.bin` (19,472 bytes), `partitions.bin` (3,072 bytes) and a merged `firmware.factory.bin` (6,418,496 bytes).

## Project metadata

`pio project metadata -e metalio_eink4_plus --json-output`, saved unchanged as `metadata-metalio_eink4_plus.json`. All fields sit under the top-level key `metalio_eink4_plus`.

Field names that describe the flash set:

- `extra.flash_images`: a list of `{"offset", "path"}` objects, with three entries:
  - `0x2000`: `.pio/build/metalio_eink4_plus/bootloader.bin`
  - `0x8000`: `.pio/build/metalio_eink4_plus/partitions.bin`
  - `0xe000`: `~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin`
- `prog_path`: `.pio/build/metalio_eink4_plus/firmware.elf` (the ELF file, not the flashable image).

**Stop condition met: the metadata has no path and no offset for the application image.** `extra` holds only `flash_images`; there is no `application_offset` key and no entry for `firmware.bin`. Three of the four images are covered; the application is not.

Other sources for the application's path and offset:

| Source | Gives | Build-produced |
|---|---|---|
| The build log's table under `Creating binary "firmware.factory.bin" with:` | all four offsets and file names; `0x10000  \| firmware.bin` | yes, but only printed when the link step runs |
| `.pio/build/metalio_eink4_plus/partitions.bin`, decoded | the offset of the `ota_0` partition (`0x10000`) | yes |
| `partitions.csv`, the `ota_0` row (`app0, app, ota_0, 0x10000, 0x640000`) | the same offset; it is the input the platform itself reads to set the application offset (`builder/main.py`, `ESP32_APP_OFFSET`) | no, a tracked input |
| `prog_path` with `.elf` replaced by `.bin` | the application's path | yes |

Task 5 does not start until the owner accepts a source.

## Prebuilt `boot_app0.bin`

- Package folder: `~/.platformio/packages/framework-arduinoespressif32`
- Image: `tools/partitions/boot_app0.bin` in that folder (8,192 bytes)
- Version: `4.0.0`, the `version` value of `~/.platformio/packages/framework-arduinoespressif32/package.json` (its `name` is `framework-arduinoespressif32`)

## Checks on untouched upstream

Measured by `tools/dink/check --measure` on 2026-12-03 (windows).

| Step | Command | Result | Duration (s) |
|---|---|---|---|
| format | `clang-format --dry-run -Werror` over `git ls-files --cached --others --exclude-standard`, filtered as `bin/clang-format-fix` filters | fail | 5 |
| static | `pio check -e metalio_eink4_plus --fail-on-defect low --fail-on-defect medium --fail-on-defect high`, configured flags, no suppression entries | pass | 141 |
| host-tests | `cmake -S test -B build/test -G Ninja -DCMAKE_BUILD_TYPE=Release -DPython3_EXECUTABLE=<python>`, `cmake --build build/test -- -k 0`, `ctest --test-dir build/test --output-on-failure -j 8` | fail | 67 |
| build | `pio run -e metalio_eink4_plus` | pass | 535 |

### Format

Files with violations (1):

- `src/main.cpp`

### Static analysis

cppcheck defect count: **0**

### Host tests

Executables that failed to build (7):

- `BmpToBmpTest`
- `BookMetadataCacheTest`
- `ChapterHtmlSlimParserTest`
- `GifBmpTest`
- `GifSupportTest`
- `KoreanLineBreakingTest`
- `TextBlockDisplayTest`

Failing tests (5):

- `TrustedTimeTimezone`
- `RemoteButtonInputIntegration`
- `SideButtonOrientation`
- `CssParserTest.FailedPromotionRestoresTheOnlyBackupCache`
- `PatchAnimatedGif`

`tools/dink/baseline.txt` holds one `windows` entry for each failure listed above.

## Hand measurement (Task 1)

The script's results above stand, and they agree with this earlier hand measurement: 7 executables fail to build and the static defect count is 0 in both. `BookMetadataCacheTest` compiles and links, but it crashes (exit code 0xc0000374) in the post-link `gtest_discover_tests` run on every Windows build, so CMake registers `BookMetadataCacheTest_NOT_BUILT` in place of its tests. The executable file stays on disk (the hand measurement's note below that Ninja deletes it is wrong), so `check` counts an executable as failed when its file is absent or CTest lists `<name>_NOT_BUILT` for it. The notes below (causes, `check-flags-mode`, inventory facts) are from the hand measurement.

Each was run on its own, logged and timed. Failures here are upstream's and are recorded, not fixed.

| Step | Command | Result | Duration |
|---|---|---|---|
| format | `git ls-files --exclude-standard`, filtered as `bin/clang-format-fix` filters, piped to `xargs -r clang-format -style=file --dry-run -Werror` (774 files) | **fail**, 2 violations | 7 s |
| static | `pio check -e metalio_eink4_plus --fail-on-defect low --fail-on-defect medium --fail-on-defect high` | **pass**, 0 defects | 144 s |
| host-tests: configure | `cmake -S test -B build/test -G Ninja -DCMAKE_BUILD_TYPE=Release` | pass | 28 s |
| host-tests: build | `cmake --build build/test -- -k 0` | **fail**, 7 executables not built | 31 s |
| host-tests: run | `ctest --test-dir build/test --output-on-failure -j 8` | **fail**, 15 of 967 (12 of 967 with the environment fixed, see below) | 9 s |
| firmware build | `pio run -e metalio_eink4_plus` | pass | 708 s |

### Format

Both violations are in `src/main.cpp`, at lines 1144 and 1182 (`code should be clang-formatted [-Wclang-format-violations]`). The file list is tracked `.c`, `.cpp`, `.h` and `.hpp` files minus `lib/EpdFont/builtinFonts/`, `lib/Epub/Epub/hyphenation/generated/`, `lib/uzlib/` and `lib/miniz/third_party/`.

### Static analysis

cppcheck defect count: **0** (`No defects found`). There is no defect list to record.

`check-flags-mode: replace`

Evidence: `pio check -e metalio_eink4_plus -v --flags "--suppress=dinkProbe"` prints the cppcheck command line (132 invocations). Every one carries `--suppress=dinkProbe` and none carries a configured flag: `--check-level=exhaustive`, `--enable=all`, `--inline-suppr` and the configured `--suppress=` entries are all absent (PlatformIO's default `--enable=warning,style,performance,portability,unusedFunction` appears instead). So `--flags` replaces `check_flags`; a script that adds a suppression must pass the configured flags again. With the configured suppressions gone, that probe run reported defects in `.pio/libdeps` and `freeink-sdk`, which the configured flags normally suppress. The probe run took 105 s.

### Host tests

The host compiler is MSYS2 UCRT64 gcc 16.2.0; `ucrt64/bin` was put first on `PATH`. GoogleTest is fetched by CMake.

**Executables that failed to build (7).** The cause differs from the plan's guess (`mkdtemp`): six fail because `std::filesystem::path::c_str()` returns `const wchar_t*` on Windows where the code needs `const char*`.

| Executable | First compiler error |
|---|---|
| `TextBlockDisplayTest` | `test/text_block_display/TextBlockDisplayTest.cpp:20:36: error: cannot convert 'const std::filesystem::path::value_type*' {aka 'const wchar_t*'} to 'const char*'` |
| `ChapterHtmlSlimParserTest` | `test/chapter_html_slim_parser/ChapterHtmlSlimParserTest.cpp:422:39:` the same error |
| `KoreanLineBreakingTest` | `test/korean_line_breaking/KoreanLineBreakingTest.cpp:212:41:` the same error |
| `GifSupportTest` | `test/gif_support/GifDecoderTest.cpp:38:37:` the same error |
| `GifBmpTest` | `test/gif_support/GifBmpTest.cpp:53:37:` the same error |
| `BmpToBmpTest` | `test/bmp_to_bmp/BmpToBmpTest.cpp:75:37:` the same error |
| `BookMetadataCacheTest` | It compiles and links; the post-link test discovery then runs it and it crashes: `GoogleTestAddTests.cmake:233: Error running test executable ... Result: Exit code 0xc0000374` (heap corruption). Ninja deletes the output, so the file is absent. |

CTest reports each as a `<name>_NOT_BUILT` test with result `Not Run`.

**Failing tests.** The first run let CMake choose the Python interpreter: it took the system Python 3.14.3, not the `.venv` 3.13.17, and the tests ran with code page 1252. That gave 15 failures. A second run with `-DPython3_EXECUTABLE=<.venv python>`, `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` gave 12: the three below marked "environment" pass there.

| Test | Kind | Failure |
|---|---|---|
| `TrustedTimeTimezone` | Python, compiles C++ | `'setenv' was not declared`, `'settimeofday' was not declared`, and a `-Werror=narrowing` on `time_t` in `lib/TrustedTime/TrustedTime.cpp:87` |
| `RemoteButtonInputIntegration` | Python, compiles C++ | `src/MappedInputManager.h:3:10: fatal error: HalDisplay.h: No such file or directory` |
| `SideButtonOrientation` | Python, compiles C++ | the same `HalDisplay.h` error |
| `PatchAnimatedGif` | Python | `AssertionError` in `assertIn(PATCH.PALETTE_NEW, ...)` |
| `CssParserTest.FailedPromotionRestoresTheOnlyBackupCache` | GoogleTest | `test/css_parser/CssParserTest.cpp:257: Value of: writer.saveToCache(true), Actual: true, Expected: false` |
| `confirmation_translations` | Python, environment | `UnicodeDecodeError: 'charmap' codec can't decode byte 0x9d`; passes with UTF-8 |
| `clipping_selection_text` | Python, environment | `UnicodeEncodeError: 'charmap' codec can't encode character '\u3042'`; passes with UTF-8 |
| `recursive_dictionary` | Python, environment | `UnicodeDecodeError: 'charmap' codec can't decode byte 0x9d`; passes with UTF-8 |

Plus the seven `_NOT_BUILT` entries above. Second-run durations: configure 7 s, build 4 s, CTest 16 s.

**Inventory facts for the scripts.**

- `ninja -t targets all` prints `<output path>: <rule>`, and an executable's rule contains `EXECUTABLE_LINKER`. Sample: `streaming_json_parser/StreamingJsonParserTest.exe: CXX_EXECUTABLE_LINKER__StreamingJsonParserTest_Release`. The output path carries the `.exe` suffix on Windows. The same rule also appears on two more lines per executable, for the generated `<name>_<hash>_tests.cmake` file (once relative, once absolute), so a parser must keep only paths ending in the executable suffix. 223 lines match in total; 75 of them are executables, which is the number of host-test executables (7 of 75 failed to build).
- `ctest --show-only=json-v1` gives each built GoogleTest's executable as `command[0]` (an absolute path with forward slashes). A Python-driven test has the Python interpreter as `command[0]`, and a `_NOT_BUILT` test has no `command` at all.
- `test/` uses both: every subdirectory registers its GoogleTest cases with `gtest_discover_tests`, and the top-level `test/CMakeLists.txt` registers 13 Python tests with `add_test`.
