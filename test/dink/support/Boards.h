#pragma once

#include <cstdint>
#include <cstring>
#include <string>

#include "catalogue/Catalogue.h"

namespace dink::test {

// Calls `visit(board, state)` for every state of the catalogue.
template <typename Visit>
void forEachState(Visit visit) {
  uint16_t count = 0;
  const boards::BoardDef* all = boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    for (uint16_t s = 0; s < all[b].stateCount; ++s) visit(all[b], all[b].states[s]);
  }
}

// Calls `visit(board, state, landscape)` once for each way a state is shown.
template <typename Visit>
void forEachShownState(Visit visit) {
  forEachState([&](const boards::BoardDef& board, const boards::StateDef& state) {
    for (uint8_t o = 0; o < boards::orientationCount(state); ++o) visit(board, state, o > 0);
  });
}

inline const boards::BoardDef* findBoard(const char* name) {
  uint16_t count = 0;
  const boards::BoardDef* all = boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    if (std::strcmp(all[b].name, name) == 0) return &all[b];
  }
  return nullptr;
}

inline const boards::StateDef* findState(const boards::BoardDef& board, const char* name) {
  for (uint16_t s = 0; s < board.stateCount; ++s) {
    if (std::strcmp(board.states[s].name, name) == 0) return &board.states[s];
  }
  return nullptr;
}

inline std::string nameOf(const boards::BoardDef& board, const boards::StateDef& state) {
  return std::string(board.name) + "/" + state.name;
}

}  // namespace dink::test
