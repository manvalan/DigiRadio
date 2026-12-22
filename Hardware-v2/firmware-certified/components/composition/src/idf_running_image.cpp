// uses-cert: stamp-file GOLD 4AA8-644C-5585-B295
/// @file
/// The running image as its ESP-IDF app descriptor describes it.

#include "composition/idf_running_image.hpp"

#include <algorithm>
#include <iterator>

#include "esp_app_desc.h"

namespace composition {

// uses-cert: stamp GOLD 374E-C821-316C-626D
boot::ImageIdentity readRunningImage()
{
    const esp_app_desc_t* description = esp_app_get_description();
    boot::ElfSha256 sha{};
    std::copy_n(std::begin(description->app_elf_sha256), sha.size(),
                sha.begin());
    return boot::ImageIdentity{.version = description->version,
                               .elfSha = sha};
}

}  // namespace composition
