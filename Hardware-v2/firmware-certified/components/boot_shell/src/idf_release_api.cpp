// uses-cert: stamp-file GOLD 3C4F-DBF0-E007-C413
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
// uses-cert: stamp GOLD 63C6-00BB-6D8E-87A5
std::string fieldText(const char (&field)[Size])
{
    return std::string(field, strnlen(field, Size));
}

}  // namespace

// uses-cert: stamp GOLD B720-A41B-62CA-F307
EspAppNames IdfReleaseApi::runningNames() const
{
    const esp_app_desc_t* description = esp_app_get_description();
    return {fieldText(description->project_name),
            fieldText(description->version)};
}

// uses-cert: stamp GOLD 30D9-C25E-CB17-F357
core::Sha256Digest IdfReleaseApi::runningElfSha256() const
{
    return core::Sha256Digest{
        std::to_array(esp_app_get_description()->app_elf_sha256)};
}

}  // namespace boot_shell
