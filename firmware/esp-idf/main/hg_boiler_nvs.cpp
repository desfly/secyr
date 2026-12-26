#include "hg_boiler_nvs.hpp"
#include "nvs.h"
namespace homeguard::idf {
using hg::boiler::Mode;
namespace {
constexpr uint32_t off_v1=0x424F0100U, auto_v1=0x424F0101U;
}
Mode load_boiler_mode() {
    nvs_handle_t h{};
    if (nvs_open("hg_boiler", NVS_READONLY, &h) != ESP_OK) return Mode::Off;
    uint32_t v{};
    const auto err=nvs_get_u32(h,"mode",&v);
    nvs_close(h);
    return err==ESP_OK && v==auto_v1 ? Mode::Auto : Mode::Off;
}
bool save_boiler_mode(Mode mode, void*) {
    if (mode!=Mode::Off && mode!=Mode::Auto) return false;
    nvs_handle_t h{};
    if (nvs_open("hg_boiler", NVS_READWRITE, &h)!=ESP_OK) return false;
    const auto err=nvs_set_u32(h,"mode",mode==Mode::Auto?auto_v1:off_v1);
    const auto commit=err==ESP_OK?nvs_commit(h):err;
    nvs_close(h);
    return commit==ESP_OK;
}
}
