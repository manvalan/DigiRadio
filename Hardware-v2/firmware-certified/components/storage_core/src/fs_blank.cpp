// uses-cert: stamp-file GOLD 49B3-6484-7BED-9006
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

/// What the two blocks of the superblock pair hold.
// uses-cert: stamp GOLD D8B3-4104-18B1-2BDB
platform::PlatformResult<FsContent> superblockContent(IBlockReader& reader)
{
    const auto first = contentAt(reader, 0);
    if (first != FsContent::Blank) {
        return first;
    }
    return contentAt(reader, kSecondSuperblockOffset);
}

/// What the evenly spaced samples after the first one hold.
// uses-cert: stamp GOLD D62B-329E-3C5E-96CD
platform::PlatformResult<FsContent> restContent(IBlockReader& reader)
{
    const auto end =
        static_cast<std::uint32_t>(kU3FsRegion.length().value());
    platform::PlatformResult<FsContent> found = FsContent::Blank;
    for (std::uint32_t at = kBlankSampleStride;
         at < end && found == FsContent::Blank; at += kBlankSampleStride) {
        found = contentAt(reader, at);
    }
    return found;
}

}  // namespace

/// A written superblock is a volume. Erased superblocks before a written
/// sample are a format cut half way, since the format erases forward.
// uses-cert: stamp GOLD 2F30-E4A6-6DAF-CFCD
platform::PlatformResult<FsContent> sampledContent(IBlockReader& reader)
{
    const auto head = superblockContent(reader);
    if (head != FsContent::Blank) {
        return head;
    }
    const auto rest = restContent(reader);
    if (rest != FsContent::Written) {
        return rest;
    }
    return FsContent::PrefixErased;
}

}  // namespace storage
