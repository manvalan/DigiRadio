// uses-cert: stamp-file GOLD 1E03-D713-BBAE-8988
/// @file
/// Check of a file name.
#include <algorithm>

#include "storage/file_types.hpp"
#include "storage/fs_limits.hpp"

namespace storage {
namespace {

/// Whether the text is a name the store takes.
// uses-cert: stamp GOLD F1D3-BD7F-7320-BE97
bool isName(std::string_view text) noexcept
{
    const bool sized = !text.empty() && text.size() <= kMaxFileNameBytes;
    return sized && !text.starts_with('.') && !text.ends_with(kTempSuffix) &&
           std::ranges::all_of(text, [](char c) {
               return kFileNameChars.find(c) != std::string_view::npos;
           });
}

}  // namespace

// uses-cert: stamp GOLD 8125-3988-939C-F391
std::expected<FileName, FsFileError> FileName::make(std::string_view text)
{
    if (!isName(text)) {
        return std::unexpected{FsFileError::BadName};
    }
    return FileName{text};
}

}  // namespace storage
