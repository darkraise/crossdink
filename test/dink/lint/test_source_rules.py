#!/usr/bin/env python3
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

LINT = Path(__file__).resolve().parent / "source_rules.py"


class Rules(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "src/dink").mkdir(parents=True)

    def tearDown(self):
        self._tmp.cleanup()

    def write(self, relative, text):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")

    def lint(self):
        result = subprocess.run(
            [sys.executable, str(LINT), "--root", str(self.root)],
            capture_output=True,
            text=True,
            timeout=120,
        )
        return result.returncode, result.stdout.replace("\r", "").splitlines()

    def assert_fails(self, relative, text, code, line=1):
        self.write(relative, text)
        status, lines = self.lint()
        self.assertEqual(status, 1, lines)
        self.assertEqual(lines, [f"source-rules: {code}: {relative}:{line}"])
        (self.root / relative).unlink()

    def assert_passes(self, relative, text):
        self.write(relative, text)
        status, lines = self.lint()
        self.assertEqual((status, lines), (0, []))
        (self.root / relative).unlink()

    def test_empty_tree_passes(self):
        self.assertEqual(self.lint(), (0, []))

    def test_a_root_without_the_sources_fails(self):
        (self.root / "src/dink").rmdir()
        self.write("docs/X.cpp", "float x;\n")
        self.assertEqual(self.lint(), (1, ["source-rules: no-sources: .:1"]))

    def test_one_scanned_folder_is_enough(self):
        (self.root / "src/dink").rmdir()
        self.assert_fails("tools/dink/simulator/X.cpp", "float x;\n", "float")
        self.assert_fails("test/dink/X.cpp", "double x;\n", "float")

    def test_a_file_that_is_not_utf8_fails(self):
        path = self.root / "src/dink/ui/X.cpp"
        path.parent.mkdir(parents=True)
        path.write_bytes(b"int a = 1;  // caf\xe9\n")
        self.assertEqual(self.lint(), (1, ["source-rules: encoding: src/dink/ui/X.cpp:1"]))

    def test_comments_and_raw_strings(self):
        self.assert_passes("src/dink/screens/X.cpp", "/* float 104 */\nint w = 2;\n")
        self.assert_passes("src/dink/screens/X.cpp", 'constexpr const char* kText = R"(float 3)";\n')
        self.assert_passes("src/dink/screens/X.cpp", 'constexpr const char* kText = R"x(a )" float 104)x";\n')
        self.assert_fails("src/dink/screens/X.cpp", "/* one\n   two 104\n   three */\nfloat y;\n", "float", line=4)
        self.assert_fails(
            "src/dink/screens/X.cpp", 'constexpr const char* kText = R"(a\nb 104)";\nint w = 3;\n', "raw-value", line=3
        )

    def test_raw_value(self):
        self.assert_fails("src/dink/screens/X.cpp", "int w = 3;\n", "raw-value")
        self.assert_passes("src/dink/screens/X.cpp", "int w = 2;\n")
        self.assert_fails("src/dink/ui/components/X.cpp", "int w = 0x10;\n", "raw-value")
        self.assert_fails("src/dink/ui/components/X.cpp", "int w = 1'000;\n", "raw-value")
        self.assert_fails("src/dink/screens/X.h", "void f();\nint16_t w = 104;\n", "raw-value", line=2)
        self.assert_passes(
            "src/dink/screens/X.cpp",
            "// 104 px\nconstexpr const char* kText = \"684 x 1216\";\nint16_t w = tokens::kSpace5;\nuint8_t n = 2u;\n",
        )
        self.assert_passes("src/dink/ui/Canvas.cpp", "constexpr int kRows = 684;\n")
        self.assert_fails(
            "src/dink/ui/components/X.cpp", "void f() { auto ink = fui::Color::Black; }\n", "toolkit-colour"
        )
        self.assert_fails("src/dink/screens/X.cpp", "void f() { Color ink = paper(); }\n", "toolkit-colour")
        self.assert_passes("src/dink/ui/Canvas.cpp", "constexpr auto kInk = fui::Color::Black;\n")

    def test_only_source_files_are_read(self):
        self.assert_passes("src/dink/screens/notes.md", "int w = 3;\n")
        self.assert_passes("src/dink/assets/FONT-SOURCES.md", "float 104\n")

    def test_forbidden_constructs(self):
        self.assert_fails("src/dink/ui/X.h", "#include <Arduino.h>\n", "include")
        self.assert_fails("src/dink/screens/X.cpp", '#include "esp_log.h"\n', "include")
        self.assert_fails("src/dink/ui/X.cpp", '#include "../../CrossPointSettings.h"\n', "include")
        self.assert_fails("src/dink/ui/X.cpp", "float x;\n", "float")
        self.assert_fails("src/dink/screens/X.cpp", "void f(double y);\n", "float")
        self.assert_fails("tools/dink/simulator/Gallery.cpp", "double y;\n", "float")
        self.assert_fails("test/dink/catalogue/Runner.cpp", "float y;\n", "float")
        self.assert_fails("src/dink/ui/X.h", "#define FREEINK_UI_GRAY16 1\n", "gray16-define")
        self.assert_fails("src/dink/ui/X.cpp", "#include <string>\nstd::string g;\n", "dynamic-init", line=2)
        self.assert_fails("src/dink/ui/X.cpp", "#include <chrono>\n", "clock")
        self.assert_fails("src/dink/screens/X.cpp", "void f() { auto now = millis(); }\n", "clock")
        self.assert_fails("src/dink/ui/X.cpp", "void f() { auto now = time(nullptr); }\n", "clock")
        self.assert_fails(
            "src/dink/screens/X.cpp", "void f(Canvas& canvas) { canvas.target().fill(r, p); }\n", "primitive"
        )
        self.assert_fails(
            "src/dink/screens/X.cpp", "void f(Canvas& canvas) { canvas.image(r, cover); }\n", "primitive"
        )
        self.assert_fails(
            "src/dink/screens/X.cpp", "void f(Canvas* canvas) { canvas->readingText(r, l, n, s); }\n", "primitive"
        )
        self.assert_fails("src/dink/screens/X.cpp", "void f(Canvas& canvas) { canvas.cover(bar); }\n", "primitive")

    def test_allowed_constructs(self):
        self.assert_passes(
            "src/dink/screens/X.cpp",
            "void f(Canvas& canvas) {\n  image(canvas, r, cover);\n  label(canvas, r, id, role, align);\n}\n",
        )
        self.assert_passes("tools/dink/simulator/Window.cpp", "double scale;\n")
        self.assert_passes("test/dink/BoardRulesTest.cpp", "float y;\n")
        self.assert_passes("src/dink/ui/X.cpp", "// a float in a comment\nconst char* f() { return \"double\"; }\n")
        self.assert_passes("src/dink/ui/components/X.cpp", "void f(Canvas& canvas) { canvas.target().fill(r, p); }\n")
        self.assert_passes("src/dink/ui/components/X.cpp", "void f(Canvas& canvas) { canvas.cover(rect); }\n")
        self.assert_passes("src/dink/screens/X.cpp", "void f(State& state) { state.cover = fixtures.cover; }\n")
        self.assert_passes("src/dink/ui/X.cpp", "int runtime(int lineTime);\nint f() { return runtime(1); }\n")

    def test_includes_that_resolve(self):
        self.write("src/dink/ui/Toolkit.h", "#pragma once\n#include <FreeInkUI.h>\n#include <FtFont.h>\n")
        self.write("freeink-sdk/libs/ui/FreeInkUI/include/FreeInkUI.h", "")
        self.write("freeink-sdk/libs/font/FreeInkFont/include/FtFont.h", "")
        self.assert_passes(
            "src/dink/screens/X.cpp",
            '#include <cstdint>\n#include <vector>\n#include <stdint.h>\n#include "../ui/Toolkit.h"\n'
            '#include "dink/ui/Toolkit.h"\n',
        )
        self.assert_passes("src/dink/ui/X.h", '#include "Toolkit.h"\n')

    def test_namespace_scope_objects(self):
        allowed = (
            "#include <cstdint>\n"
            "namespace dink::ui {\n"
            "namespace {\n"
            "constexpr uint8_t kSolid = 255;\n"
            "constexpr const char* kNames[] = {\"a\", \"b\"};\n"
            "bool rasterize(Font& font, uint32_t codepoint = 0);\n"
            "}  // namespace\n"
            "using Frame = fui::Frame<64>;\n"
            "namespace fui = freeink::ui;\n"
            "enum class Role : uint8_t { Caption, Body };\n"
            "struct Props {\n  int16_t width = 0;\n  std::string text;\n};\n"
            "class Canvas;\n"
            "template <typename T>\nT twice(T value) { return value + value; }\n"
            "Canvas::Canvas(const Init& init) : display_(init.display), inverted_{init.display}, theme_(init.theme) {\n"
            "  std::string local;\n"
            "}\n"
            "bool operator==(const Props& a, const Props& b);\n"
            "int16_t width(const Props& props) {\n  static const int kLocal = 1;\n  return props.width;\n}\n"
            "extern const uint8_t kTable[];\n"
            "static_assert(sizeof(Props) > 0, \"props\");\n"
            "}  // namespace dink::ui\n"
        )
        self.assert_passes("src/dink/ui/X.cpp", allowed)
        self.assert_fails("src/dink/ui/X.cpp", "namespace dink {\nstd::vector<int> g = {1, 2};\n}\n", "dynamic-init", 2)
        self.assert_fails("src/dink/ui/X.cpp", "namespace {\nstd::string g{\"x\"};\n}\n", "dynamic-init", 2)
        self.assert_fails("src/dink/screens/X.cpp", "static Table g(\"x\");\n", "dynamic-init")
        self.assert_fails("src/dink/screens/X.cpp", "const int kCount = compute();\n", "dynamic-init")
        self.assert_fails(
            "src/dink/ui/X.cpp", "void f() {\n  int x = 0;\n}\n\nconst auto g = [] { return 1; }();\n", "dynamic-init", 5
        )
        self.assert_passes("test/dink/catalogue/X.cpp", "std::string g;\n")

    def test_look_leftovers(self):
        for relative in ("src/dink/ui/Looks.h", "test/dink/catalogue/LookBoard.cpp"):
            self.assert_fails(relative, "// the look round\n", "look-leftover")
        self.assert_passes("src/dink/ui/Looking.h", "// not the look round\n")

        fonts = "src/dink/assets/fonts"
        for name in ("Bitter-wght.ttf", "Literata-Regular.ttf", "OFL-Bitter.txt"):
            self.write(f"{fonts}/{name}", "")
        self.assertEqual(self.lint(), (0, []))
        self.write(f"{fonts}/BeVietnamPro-Regular.ttf", "")
        self.write(f"{fonts}/BeVietnamPro-Bold.ttf", "")
        self.assertEqual(self.lint(), (1, [f"source-rules: font-weights: {fonts}:1"]))

    def test_every_finding_is_listed(self):
        self.write("src/dink/screens/A.cpp", "int a = 3;\nfloat b;\n")
        self.write("src/dink/screens/B.cpp", "int c = 9;\n")
        status, lines = self.lint()
        self.assertEqual(status, 1)
        self.assertEqual(
            lines,
            [
                "source-rules: raw-value: src/dink/screens/A.cpp:1",
                "source-rules: float: src/dink/screens/A.cpp:2",
                "source-rules: raw-value: src/dink/screens/B.cpp:1",
            ],
        )


if __name__ == "__main__":
    unittest.main()
