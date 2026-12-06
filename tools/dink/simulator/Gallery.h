#pragma once

#include <string>

#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"

namespace dink::sim {

// The name `dink-sim render` gives a state's image and record, without the
// extension: <state>.<light|night>.<en|vi>, with .landscape after it for the
// state shown on its side.
std::string imageStem(const boards::StateDef& state, ui::Theme theme, ui::Lang lang, bool landscape);

struct GalleryPaths {
  // Where `dink-sim render` wrote: one folder per board.
  std::string images;
  // Where the pages go.
  std::string out;
  // The approved images, one folder per board; empty or absent for none. A
  // line `<board>: <message>` of unavailable.txt in it is shown on that
  // board's page.
  std::string approved;
};

// Writes index.html and one page per board of the catalogue into `out`. The
// pages name the images by relative path and nothing outside the disk. On
// failure `failedPath` names what could not be read or written.
bool writeGallery(const GalleryPaths& paths, std::string* failedPath);

}  // namespace dink::sim
