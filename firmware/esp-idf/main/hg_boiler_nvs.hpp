#pragma once
#include "homeguard/boiler_policy.hpp"
namespace homeguard::idf {
// No writes on load, no erase, no interaction with existing NVS keys.
hg::boiler::Mode load_boiler_mode();
bool save_boiler_mode(hg::boiler::Mode mode, void*);
}
