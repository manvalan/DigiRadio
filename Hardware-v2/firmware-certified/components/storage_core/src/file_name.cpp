// uses-cert: stamp-file GOLD FFE2-D76E-1C46-2FB6
/// @file
/// Check of a file name.
#include <algorithm>

#include "storage/file_types.hpp"
#include "storage/fs_limits.hpp"

namespace storage {
namespace {

/// Whether the text is a name the store takes.
// uses-cert: stamp GOLD E4D9-045A-303D-84CB
bool isName(std::string_view text) noexcept
{
    const bool sized = !text.empty() && text.size() <= kMaxFileNameBytes;
    return sized && !text.starts_with('.') && !text.ends_with(kTempSuffix) &&
           std::ranges::all_of(text, [](char c) {
               return kFileNameChars.find(c) != std::string_view::npos;
           });
}

}  // namespace

// uses-cert: stamp GOLD A2AC-2668-D40B-2650
std::expected<FileName, FsFileError> FileName::make(std::string_view text)
{
    if (!isName(text)) {
        return std::unexpected{FsFileError::BadName};
    }
    return FileName{text};
}

}  // namespace storage
