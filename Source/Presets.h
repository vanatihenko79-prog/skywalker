#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstdint>
#include "ParamTable.h"

namespace sky {

struct Preset {
  std::string category, name;
  std::vector<std::pair<int, float>> values;  // (param id enum, real value)
};

const std::vector<Preset>& allPresets();
Preset randomPreset(uint32_t seed, bool single);

} // namespace sky
