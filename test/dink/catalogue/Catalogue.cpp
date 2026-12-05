#include "Catalogue.h"

#include <vector>

namespace dink::boards {

const BoardDef* catalogue(uint16_t* count) {
  static const std::vector<BoardDef> boards = [] {
    std::vector<BoardDef> all;
    all.push_back(componentsBoard());
    all.push_back(homeBoard());
    all.push_back(libraryBoard());
    all.push_back(readingPageBoard());
    all.push_back(readerChromeBoard());
    all.push_back(textSheetBoard());
    all.push_back(quickPanelBoard());
    all.push_back(bookSheetBoard());
    all.push_back(settingsBoard());
#if defined(DINK_PROBE_BOARD)
    all.push_back(probeBoard());
#endif
    return all;
  }();
  *count = static_cast<uint16_t>(boards.size());
  return boards.data();
}

}  // namespace dink::boards
