// uses-cert: stamp-file GOLD 315D-C6BB-54FD-38FA
/// @file
/// The sample of U3.
#include "storage/fs_blank.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "storage/fs_blank_constants.hpp"

namespace storage {
namespace {

/// What the sample at the offset holds.
// uses-cert: stamp GOLD 4283-5C20-4C07-4CCA
platform::PlatformResult<FsContent> contentAt(IBlockReader& reader,
                                              std::uint32_t offset)
{
    std::array<std::uint8_t, kBlankSampleBytes> bytes{};
    const auto got = reader.read(offset, bytes);
    if (!got) {
        return std::unexpected{got.error()};
    }
    if (*got != bytes.size()) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    const bool erased = std::ranges::all_of(
        bytes, [](std::uint8_t byte) { return byte == kErasedByte; });
    return erased ? FsContent::Blank : FsContent::Written;
}

}  // namespace

// uses-cert: stamp GOLD D373-B70E-9365-3FB9
platform::PlatformResult<FsContent> sampledContent(IBlockReader& reader)
{
    const auto end =
        static_cast<std::uint32_t>(kU3FsRegion.length().value());
    auto found = contentAt(reader, kSecondSuperblockOffset);
    for (std::uint32_t at = 0; at < end && found == FsContent::Blank;
         at += kBlankSampleStride) {
        found = contentAt(reader, at);
    }
    return found;
}

}  // namespace storage
