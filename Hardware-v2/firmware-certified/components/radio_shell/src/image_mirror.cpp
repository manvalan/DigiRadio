// uses-cert: stamp-file GOLD D671-A95C-99AF-648C
/// @file
/// First fill of the image file on U3.
#include "radio_shell/image_mirror.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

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

// uses-cert: stamp GOLD 0054-CCCE-3D8A-52DA
ImageMirror::ImageMirror(const radio::IFlashReader& internal) noexcept
    : internal_(internal)
{
}

// uses-cert: stamp GOLD F187-5E06-D8BE-B984
void ImageMirror::afterMount(storage::IFileWriter& writer,
                             const storage::IFileReader& reader)
{
    outcome_ = run(writer, reader);
}

// uses-cert: stamp GOLD 02A5-D5EF-3CC6-8017
std::optional<MirrorOutcome> ImageMirror::outcome() const noexcept
{
    return outcome_;
}

// uses-cert: stamp GOLD 0EAD-8FD7-7C2E-250A
MirrorOutcome ImageMirror::run(storage::IFileWriter& writer,
                               const storage::IFileReader& reader) const
{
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

// uses-cert: stamp GOLD 8BC6-BA8C-1D6D-C54B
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

// uses-cert: stamp GOLD CE07-9135-5E94-C84A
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

// uses-cert: stamp GOLD 448D-DCF9-988F-9303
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

// uses-cert: stamp GOLD C25C-6F1A-3ACF-F77A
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
