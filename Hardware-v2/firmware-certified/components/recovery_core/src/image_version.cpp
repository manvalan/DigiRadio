// uses-cert: stamp-file GOLD 5859-6F79-0B32-C1EB
/// @file
/// The rules of the version of an image.

#include "recovery/image_version.hpp"

#include <utility>

#include "core/firmware_version.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// True for nothing, or for a separator followed by allowed characters.
// uses-cert: stamp GOLD 1849-EB5F-8AD1-E940
bool isSuffix(std::string_view text) noexcept
{
    if (text.empty()) {
        return true;
    }
    return text.size() > 1 && text.front() == kSuffixSeparator &&
           text.find_first_not_of(kSuffixCharacters) ==
               std::string_view::npos;
}

}  // namespace

// uses-cert: stamp GOLD BA0A-E6CE-8B25-300B
std::optional<ImageVersion> ImageVersion::parse(std::string_view text)
{
    if (!text.starts_with(kVersionPrefix)) {
        return std::nullopt;
    }
    const std::string_view name = text.substr(1);
    const std::size_t cut = name.find(kSuffixSeparator);
    const std::string_view suffix = cut == std::string_view::npos
                                        ? std::string_view()
                                        : name.substr(cut);
    if (!core::FirmwareVersion::parse(name.substr(0, cut)) ||
        !isSuffix(suffix)) {
        return std::nullopt;
    }
    return ImageVersion(std::string(text));
}

// uses-cert: stamp GOLD 9DBA-36C4-9A80-10B3
ImageVersion::ImageVersion(std::string text) : text_(std::move(text)) {}

}  // namespace recovery
