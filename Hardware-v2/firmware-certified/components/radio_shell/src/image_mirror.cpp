// uses-cert: stamp-file GOLD 98A3-282B-EB11-623A
/// @file
/// First fill of the image file on U3.
#include "radio_shell/image_mirror.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

#include "radio/image_store_constants.hpp"
#include "radio/service_constants.hpp"
#include "radio/store_inspector.hpp"
#include "radio_shell/u3_image_constants.hpp"

namespace radio_shell {

namespace {

using Bytes = core::Size<core::bytes>;

/// The end of the last image: the bytes of the store worth copying.
// uses-cert: stamp GOLD 62DF-EF5D-A781-F6C1
Bytes storeEnd(const radio::StoreHeader& header) noexcept
{
    Bytes end{static_cast<Bytes::Rep>(radio::kStoreHeaderSize)};
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        const radio::BlobEntry entry =
            header.entry(static_cast<radio::BlobId>(i));
        end = std::max(end, entry.offset.fromOrigin() + entry.size);
    }
    return end;
}

/// The size of a valid internal store, or nothing.
// uses-cert: stamp GOLD 6A65-93DC-EFEC-620C
std::optional<Bytes> validSize(const radio::IFlashReader& internal)
{
    std::array<std::uint8_t, radio::kStoreScratchBytes> scratch{};
    if (radio::inspectStore(internal, scratch).state !=
        radio::StoreState::Valid) {
        return std::nullopt;
    }
    const auto header = radio::readStoreHeader(internal);
    return header ? std::optional<Bytes>{storeEnd(*header)} : std::nullopt;
}

/// The outcome of a write that failed with this error.
// uses-cert: stamp GOLD 04D7-991C-BB58-4CD8
MirrorOutcome outcomeOf(storage::FsFileError error) noexcept
{
    if (error == storage::FsFileError::OtaRunning) {
        return MirrorOutcome::OtaRunning;
    }
    if (error == storage::FsFileError::NotMounted) {
        return MirrorOutcome::NotMounted;
    }
    return MirrorOutcome::Failed;
}

}  // namespace

// uses-cert: stamp GOLD D595-D360-A0BC-A500
ImageMirror::ImageMirror(const radio::IFlashReader& internal,
                         const boot::IUpdatePower& power) noexcept
    : internal_(internal), power_(power)
{
}

// uses-cert: stamp GOLD EB37-0C02-0018-7A5D
void ImageMirror::afterMount(storage::IFileWriter& writer,
                             const storage::IFileReader& reader)
{
    outcome_.store(run(writer, reader));
}

// uses-cert: stamp GOLD 64A8-F8E8-CF9F-1E3A
MirrorOutcome ImageMirror::outcome() const noexcept
{
    return outcome_.load();
}

// uses-cert: stamp GOLD 6D44-5630-3AAC-3F8B
MirrorOutcome ImageMirror::run(storage::IFileWriter& writer,
                               const storage::IFileReader& reader) const
{
    if (power_.now() == boot::UpdatePower::TooLow) {
        return MirrorOutcome::BatteryLow;
    }
    const auto name = storage::FileName::make(kU3ImageFileName);
    const std::optional<Bytes> size = validSize(internal_);
    if (!name.has_value() || !size.has_value()) {
        return MirrorOutcome::NoSource;
    }
    const auto stored = reader.size(*name);
    if (!stored.has_value()) {
        return outcomeOf(stored.error());
    }
    if (*stored == size && isThere(reader, *name)) {
        return MirrorOutcome::AlreadyThere;
    }
    return copy(writer, *name, *size);
}

// uses-cert: stamp GOLD 9ED8-F603-8579-7D6B
bool ImageMirror::isThere(const storage::IFileReader& reader,
                          const storage::FileName& name) const
{
    std::array<std::uint8_t, radio::kStoreHeaderSize> mine{};
    std::array<std::uint8_t, radio::kStoreHeaderSize> theirs{};
    const auto own = internal_.read(radio::StoreOffset{Bytes{0}}, mine);
    const auto read = reader.readAt(name, Bytes{0}, theirs);
    return own && read && *own == mine.size() &&
           read->value() == theirs.size() && mine == theirs;
}

// uses-cert: stamp GOLD 0658-7021-AFD3-6E64
MirrorOutcome ImageMirror::copy(storage::IFileWriter& writer,
                                const storage::FileName& name,
                                Bytes size) const
{
    const auto written = writer.begin(name, size)
                             .and_then([&] { return stream(writer, size); })
                             .and_then([&] { return writer.commit(); });
    if (written.has_value()) {
        return MirrorOutcome::Copied;
    }
    writer.abort();
    return outcomeOf(written.error());
}

// uses-cert: stamp GOLD D6A3-3FDF-F49A-5901
std::expected<void, storage::FsFileError> ImageMirror::stream(
    storage::IFileWriter& writer, Bytes size) const
{
    std::array<std::uint8_t, kMirrorBlockBytes> block{};
    for (Bytes at{0}; at < size;) {
        const auto want = std::min<std::size_t>(
            block.size(), static_cast<std::size_t>((size - at).value()));
        const auto added = copyBlock(writer, at, std::span(block).first(want));
        if (!added) {
            return added;
        }
        at = at + Bytes{static_cast<Bytes::Rep>(want)};
    }
    return {};
}

// uses-cert: stamp GOLD 1BF7-704D-14FF-3310
std::expected<void, storage::FsFileError> ImageMirror::copyBlock(
    storage::IFileWriter& writer, Bytes at,
    std::span<std::uint8_t> block) const
{
    const auto got = internal_.read(radio::StoreOffset{at}, block);
    if (!got || *got != block.size()) {
        return std::unexpected(storage::FsFileError::Io);
    }
    return writer.append(block);
}

}  // namespace radio_shell
