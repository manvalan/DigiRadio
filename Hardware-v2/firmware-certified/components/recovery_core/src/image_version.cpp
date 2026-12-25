// uses-cert: stamp-file GOLD 1BCE-FF52-A13A-BE0D
/// @file
/// The rules of the version of an image.

#include "recovery/image_version.hpp"

#include <utility>

#include "core/firmware_version.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// True for nothing, or for a separator followed by allowed characters.
// uses-cert: stamp GOLD 998F-6636-E95E-6F61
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

// uses-cert: stamp GOLD F13C-912D-3931-087C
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

// uses-cert: stamp GOLD 6C5B-D37C-8454-7A00
ImageVersion::ImageVersion(std::string text) : text_(std::move(text)) {}

}  // namespace recovery
