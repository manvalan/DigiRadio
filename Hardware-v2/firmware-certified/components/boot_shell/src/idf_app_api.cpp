// uses-cert: stamp-file GOLD E063-5A38-B739-8D18
/// @file
/// ESP-IDF forwarder of the app description seam.

#include "boot_shell/idf_app_api.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "esp_app_desc.h"

namespace boot_shell {

// uses-cert: stamp GOLD 3A2D-2523-349A-0465
core::Sha256Digest IdfAppApi::runningImageDigest() const
{
    const esp_app_desc_t* description = esp_app_get_description();
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    static_assert(sizeof(esp_app_desc_t::app_elf_sha256) ==
                  core::Sha256Tag::kLength);
    std::ranges::copy(description->app_elf_sha256, raw.begin());
    return core::Sha256Digest{raw};
}

}  // namespace boot_shell
