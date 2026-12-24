// uses-cert: stamp-file GOLD EC18-6118-3407-A392
/// @file
/// ESP-IDF forwarders of the release seam.

#include "boot_shell/idf_release_api.hpp"

#include <array>
#include <cstddef>
#include <cstring>
#include <string>

#include "esp_app_desc.h"

namespace boot_shell {

namespace {

/// The text of a descriptor field, which may fill it without terminator.
template <std::size_t Size>
// uses-cert: stamp GOLD 3EEF-3E0B-1544-42E5
std::string fieldText(const char (&field)[Size])
{
    return std::string(field, strnlen(field, Size));
}

}  // namespace

// uses-cert: stamp GOLD 49F7-3328-DFF5-CA05
EspAppNames IdfReleaseApi::runningNames() const
{
    const esp_app_desc_t* description = esp_app_get_description();
    return {fieldText(description->project_name),
            fieldText(description->version)};
}

// uses-cert: stamp GOLD 1F30-E5B0-E5CE-B946
core::Sha256Digest IdfReleaseApi::runningElfSha256() const
{
    return core::Sha256Digest{
        std::to_array(esp_app_get_description()->app_elf_sha256)};
}

}  // namespace boot_shell
