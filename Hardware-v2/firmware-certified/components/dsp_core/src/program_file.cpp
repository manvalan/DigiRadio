// uses-cert: stamp-file GOLD 716D-53CB-A76C-6A22
/// @file
/// Checks and making of the program file.

#include "dsp/program_file.hpp"

#include <algorithm>
#include <array>

#include "dsp/big_endian.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Field = std::span<std::uint8_t>;
using Checked = std::expected<Bytes, ProgramFileDefect>;

/// The length of the bytes as a quantity.
// uses-cert: stamp GOLD B482-CBE1-292F-8D4F
core::Size<core::bytes> sizeOf(Bytes bytes)
{
    return core::Size<core::bytes>{
        static_cast<core::Size<core::bytes>::Rep>(bytes.size())};
}

/// True when a file of a known format starts here.
// uses-cert: stamp GOLD 84A6-4FB1-855D-765E
bool hasKnownStart(Bytes file)
{
    return std::ranges::equal(
               file.first(kProgramFileMagic.size()), kProgramFileMagic)
        && file[kProgramFileVersionOffset]
            == static_cast<std::uint8_t>(ProgramFileVersion::V1);
}

/// The number held by a 4-byte field of the header.
// uses-cert: stamp GOLD A7FF-0952-AF6F-D5C1
std::uint32_t numberAt(Bytes file, std::size_t offset)
{
    return readBigEndian(file.subspan(offset, kProgramFileNumberBytes));
}

/// The header of a file that starts as a known format.
// uses-cert: stamp GOLD 1D8C-4471-4C96-5120
ProgramFileHeader headerOf(Bytes file)
{
    std::array<std::uint8_t, kProgramIdentityBytes> identity{};
    std::ranges::copy(
        file.subspan(kProgramFileIdentityOffset, identity.size()),
        identity.begin());
    return {ProgramFileVersion::V1,
            core::Size<core::bytes>{numberAt(file, kProgramFileLengthOffset)},
            Crc32{numberAt(file, kProgramFileCrcOffset)},
            ProgramIdentity{identity}};
}

/// The image, when it is the one the header and the firmware describe.
// uses-cert: stamp GOLD A2AE-508E-1A35-7DDB
Checked checkedImage(const ProgramFileHeader& header, Bytes image,
                     const ProgramIdentity& expected)
{
    if (header.imageBytes != sizeOf(image)
        || header.imageBytes > kProgramImageMaxBytes) {
        return std::unexpected(ProgramFileDefect::BadLength);
    }
    if (header.identity != expected) {
        return std::unexpected(ProgramFileDefect::OtherProgram);
    }
    if (header.crc != Crc32::of(image)) {
        return std::unexpected(ProgramFileDefect::BadCrc);
    }
    return image;
}

/// Writes the header at the start of out, which holds at least a header.
// uses-cert: stamp GOLD C678-81A1-7CE7-0D57
void writeHeader(const ProgramFileHeader& header, Field out)
{
    std::ranges::copy(kProgramFileMagic, out.begin());
    out[kProgramFileVersionOffset] =
        static_cast<std::uint8_t>(header.version);
    writeBigEndian(
        out.subspan(kProgramFileLengthOffset, kProgramFileNumberBytes),
        static_cast<std::uint32_t>(header.imageBytes.value()));
    writeBigEndian(
        out.subspan(kProgramFileCrcOffset, kProgramFileNumberBytes),
        header.crc.value());
    std::ranges::copy(header.identity.bytes(),
                      out.subspan(kProgramFileIdentityOffset).begin());
}

}  // namespace

// uses-cert: stamp GOLD 2E64-BD32-D577-3AA7
Checked parseProgramFile(Bytes file, const ProgramIdentity& expected)
{
    if (file.size() < kProgramFileHeaderBytes) {
        return std::unexpected(ProgramFileDefect::BadLength);
    }
    if (!hasKnownStart(file)) {
        return std::unexpected(ProgramFileDefect::BadHeader);
    }
    return checkedImage(headerOf(file),
                        file.subspan(kProgramFileHeaderBytes), expected);
}

// uses-cert: stamp GOLD CE2C-423A-F9C2-2F04
Checked makeProgramFile(Bytes image, const ProgramIdentity& identity,
                        Field out)
{
    const std::size_t total = kProgramFileHeaderBytes + image.size();
    if (sizeOf(image) > kProgramImageMaxBytes || out.size() < total) {
        return std::unexpected(ProgramFileDefect::BadLength);
    }
    writeHeader({ProgramFileVersion::V1, sizeOf(image), Crc32::of(image),
                 identity},
                out);
    std::ranges::copy(image,
                      out.subspan(kProgramFileHeaderBytes).begin());
    return Bytes{out.first(total)};
}

}  // namespace dsp
