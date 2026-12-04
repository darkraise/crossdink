#pragma once

// The one place Crossdink names the SDK's UI toolkit and font engine.
//
// Inside namespace dink a bare `ui::` is dink::ui, so toolkit types are
// written `fui::X` and font engine types `ffont::X`.

#include <FreeInkUI.h>
#include <FreeInkUIDisplayTarget.h>
#include <FtFont.h>

namespace dink {

namespace fui = freeink::ui;
namespace ffont = freeink::font;

}  // namespace dink
