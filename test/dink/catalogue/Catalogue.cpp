#include "Catalogue.h"

#include <cstring>
#include <vector>

namespace dink::boards {

const GlobalNote kGlobalNotes[] = {
    {"offline", "unreachable: no boarded screen needs the network, and Wi-Fi is off by default"},
    {"no SD card", "the No SD card screen replaces Home, Library and the reader"},
    {"low battery", "a mark in the status strip; at the critical level the Low battery screen takes over"},
};
const uint8_t kGlobalNoteCount = sizeof(kGlobalNotes) / sizeof(kGlobalNotes[0]);

bool isScreenBoard(const BoardDef& board) {
  return std::strcmp(board.name, "components") != 0 && std::strcmp(board.name, "probe") != 0;
}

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
    all.push_back(firstRunSetupBoard());
    all.push_back(sleepScreenBoard());
    all.push_back(noSdCardBoard());
    all.push_back(lowBatteryBoard());
    all.push_back(crashReportBoard());
    all.push_back(firmwareUpdateBoard());
#if defined(DINK_PROBE_BOARD)
    all.push_back(probeBoard());
#endif
    return all;
  }();
  *count = static_cast<uint16_t>(boards.size());
  return boards.data();
}

}  // namespace dink::boards
