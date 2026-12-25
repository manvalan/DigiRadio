// uses-cert: stamp-file GOLD 9BDB-6CEC-1458-5FAF
/// @file
/// The read of the page file and the names of its failures.

#include "composition/page_loader.hpp"

#include "core/quantity.hpp"
#include "net_shell/page_envelope.hpp"
#include "net_shell/page_file_constants.hpp"

namespace composition {

namespace {

/// Why the built-in copy stays after a failed file call.
// uses-cert: stamp GOLD 84D8-5600-3ABB-F269
api::PageFallback fallbackOf(storage::FsFileError error)
{
    switch (error) {
    case storage::FsFileError::NotMounted:
        return api::PageFallback::NoVolume;
    case storage::FsFileError::NotFound:
        return api::PageFallback::NotFound;
    default:
        return api::PageFallback::ReadError;
    }
}

/// Why the built-in copy stays after a file that does not parse.
// uses-cert: stamp GOLD FEE7-EE53-AE2D-CA87
api::PageFallback fallbackOf(net_shell::PageFileError error)
{
    return error == net_shell::PageFileError::TooLarge
               ? api::PageFallback::TooLarge
               : api::PageFallback::Envelope;
}

/// The size of the page file, or why it cannot be read.
// uses-cert: stamp GOLD D9D7-5D66-C913-C049
std::expected<std::size_t, api::PageFallback> sizeOf(
    const storage::IFileReader& reader, const storage::FileName& name)
{
    const auto size = reader.size(name);
    if (!size) {
        return std::unexpected(fallbackOf(size.error()));
    }
    if (!*size) {
        return std::unexpected(api::PageFallback::NotFound);
    }
    return static_cast<std::size_t>((*size)->value());
}

}  // namespace

// uses-cert: stamp GOLD C019-2C08-028F-A876
void PageLoader::load(const storage::IFileReader& reader)
{
    const auto file = readFile(reader);
    if (!file) {
        parts_.source.servingBuiltIn(file.error());
        return;
    }
    const auto image = net_shell::PageEnvelope::parse(*file);
    if (!image) {
        parts_.source.servingBuiltIn(fallbackOf(image.error()));
        return;
    }
    stage(*image);
}

std::expected<std::span<const std::uint8_t>, api::PageFallback>
// uses-cert: stamp GOLD 1E91-9995-68CF-617E
PageLoader::readFile(const storage::IFileReader& reader)
{
    const auto name = storage::FileName::make(net_shell::kPageFileName);
    const auto size = name ? sizeOf(reader, *name)
                           : std::unexpected(api::PageFallback::ReadError);
    if (!size) {
        return std::unexpected(size.error());
    }
    if (*size > parts_.scratch.size()) {
        return std::unexpected(api::PageFallback::TooLarge);
    }
    const auto room = parts_.scratch.first(*size);
    const auto read =
        reader.readAt(*name, core::Size<core::bytes>{0}, room);
    if (!read || static_cast<std::size_t>(read->value()) != *size) {
        return std::unexpected(read ? api::PageFallback::ReadError
                                    : fallbackOf(read.error()));
    }
    return room;
}

// uses-cert: stamp GOLD 61B6-8A31-BD9C-EC69
void PageLoader::stage(const net_shell::PageImage& image)
{
    switch (parts_.page.stage(image)) {
    case net_shell::StageResult::Staged:
        parts_.source.servingU3(image.tag());
        return;
    case net_shell::StageResult::TooLarge:
        parts_.source.servingBuiltIn(api::PageFallback::TooLarge);
        return;
    case net_shell::StageResult::Busy:
        parts_.source.servingBuiltIn(api::PageFallback::Loading);
        return;
    }
}

}  // namespace composition
