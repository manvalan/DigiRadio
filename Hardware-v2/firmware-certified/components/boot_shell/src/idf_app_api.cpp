// uses-cert: stamp-file GOLD 892C-6FCF-96B8-BB31
/// @file
/// ESP-IDF forwarder of the application seam.

#include "boot_shell/idf_app_api.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "core/id_constants.hpp"
#include "esp_app_desc.h"

namespace boot_shell {

// uses-cert: stamp GOLD 3A19-CE25-2EA5-7562
core::Sha256Digest IdfAppApi::runningElfSha() const
{
    const esp_app_desc_t* description = esp_app_get_description();
    std::array<std::uint8_t, core::kSha256DigestLength> digest{};
    std::ranges::copy(description->app_elf_sha256, digest.begin());
    return core::Sha256Digest{digest};
}

}  // namespace boot_shell
