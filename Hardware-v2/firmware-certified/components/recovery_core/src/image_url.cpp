// uses-cert: stamp-file GOLD FD40-BBC6-C1DA-CDD0
/// @file
/// The rules of the address of a recovery image.

#include "recovery/image_url.hpp"

#include <utility>

#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// The file named after the release folder of the site, if the text is in it.
// uses-cert: stamp GOLD B289-8C64-01AD-78D7
std::optional<std::string_view> fileOfRelease(std::string_view text)
{
    if (!text.starts_with(kSiteBase)) {
        return std::nullopt;
    }
    const std::string_view path = text.substr(kSiteBase.size());
    if (!path.starts_with(kFirmwarePath)) {
        return std::nullopt;
    }
    return path.substr(kFirmwarePath.size());
}

/// True for a file name that stays inside the folder.
// uses-cert: stamp GOLD 564C-CA17-1BC9-38DF
bool staysInFolder(std::string_view file)
{
    return !file.empty() &&
           file.find_first_not_of(kFileCharacters) == std::string_view::npos &&
           file.find(kParentSegment) == std::string_view::npos;
}

}  // namespace

// uses-cert: stamp GOLD 5542-449A-891B-759B
std::optional<ImageUrl> ImageUrl::parse(std::string_view text)
{
    const auto file = fileOfRelease(text);
    if (text.size() > kImageUrlMaxBytes || !file || !staysInFolder(*file)) {
        return std::nullopt;
    }
    return ImageUrl(std::string(text));
}

// uses-cert: stamp GOLD 4613-8D22-8A7B-A300
ImageUrl::ImageUrl(std::string text) : text_(std::move(text)) {}

}  // namespace recovery
