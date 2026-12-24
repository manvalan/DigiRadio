// uses-cert: stamp-file GOLD C0B1-2A61-4A20-6380
/// @file
/// Chunked read and CRC comparison of a stored image.
#include "storage/image_verifier.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <span>

#include "storage/crc32.hpp"

namespace storage {
namespace {

/// Whether the reader filled the whole buffer from the offset.
// uses-cert: stamp GOLD 7D34-A6FB-3B68-232F
bool readWhole(IBlockReader& reader, std::uint32_t offset,
               std::span<std::uint8_t> buffer)
{
    const auto got = reader.read(offset, buffer);
    return got.has_value() && *got == buffer.size();
}

/// CRC of the first size bytes, or nothing when any of them was not read.
// uses-cert: stamp GOLD 1D67-7A1F-9BE9-CA1A
std::optional<std::uint32_t> crcOfStored(IBlockReader& reader,
                                         std::uint32_t size)
{
    std::array<std::uint8_t, kVerifyChunkBytes> buffer{};
    Crc32 crc;
    for (std::uint32_t offset = 0; offset < size;) {
        const std::span chunk = std::span{buffer}.first(
            std::min<std::size_t>(size - offset, buffer.size()));
        if (!readWhole(reader, offset, chunk)) {
            return std::nullopt;
        }
        crc.update(chunk);
        offset += static_cast<std::uint32_t>(chunk.size());
    }
    return crc.value();
}

}  // namespace

// uses-cert: stamp GOLD 6951-D4AB-407E-5F2E
ImageVerdict verifyImage(IBlockReader& reader,
                         const ImageExpectation& expected)
{
    const auto actual = crcOfStored(reader, expected.size);
    if (!actual) {
        return ImageVerdict::ReadError;
    }
    return *actual == expected.crc32 ? ImageVerdict::Match
                                     : ImageVerdict::Mismatch;
}

}  // namespace storage
