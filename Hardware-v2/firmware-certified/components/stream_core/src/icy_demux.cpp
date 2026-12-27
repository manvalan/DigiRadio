// uses-cert: stamp-file GOLD 4F42-227A-7DBE-EB2E
/// @file
/// The three parts of an ICY stream: audio, length byte, metadata.

#include "stream/icy_demux.hpp"

#include <algorithm>
#include <optional>
#include <string_view>

namespace stream {

namespace {

/// The bytes between the quotes of StreamTitle, when the block holds it all.
// uses-cert: stamp GOLD 6202-027B-BE4F-119A
std::optional<std::string_view> titleWritten(std::string_view block) noexcept
{
    const std::size_t key = block.find(kIcyTitleKey);
    if (key == std::string_view::npos) {
        return std::nullopt;
    }
    const std::size_t begin = key + kIcyTitleKey.size();
    const std::size_t end = block.find(kIcyValueEnd, begin);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    return block.substr(begin, end - begin);
}

}  // namespace

// uses-cert: stamp GOLD B523-C443-FCBD-ED75
IcyDemux::IcyDemux(IcyMetaInterval interval) noexcept
    : interval_(interval),
      audioLeft_(static_cast<std::size_t>(interval.bytes().value()))
{
}

// uses-cert: stamp GOLD 22F6-729F-9715-39E1
void IcyDemux::push(std::span<const std::uint8_t> in, IAudioBytes& out)
{
    if (!interval_.present() && !in.empty()) {
        out.appendAudio(in);
        return;
    }
    while (!in.empty()) {
        if (audioLeft_ > 0) {
            takeAudio(in, out);
        } else if (metadataLeft_ > 0) {
            takeMetadata(in);
        } else {
            takeLength(in);
        }
    }
}

// uses-cert: stamp GOLD C5E6-3500-7E51-F6F2
const StreamTitle& IcyDemux::title() const noexcept { return title_; }

// uses-cert: stamp GOLD 906B-097A-0FC9-6CD6
std::uint32_t IcyDemux::titleChanges() const noexcept { return changes_; }

// uses-cert: stamp GOLD 3698-A927-27B4-E21F
void IcyDemux::takeAudio(std::span<const std::uint8_t>& in, IAudioBytes& out)
{
    const std::size_t count = std::min(audioLeft_, in.size());
    out.appendAudio(in.first(count));
    in = in.subspan(count);
    audioLeft_ -= count;
}

// uses-cert: stamp GOLD A943-ECE6-F8D5-B7FE
void IcyDemux::takeLength(std::span<const std::uint8_t>& in) noexcept
{
    metadataLeft_ = in.front() * kIcyLengthUnit;
    blockSize_ = 0;
    in = in.subspan(1);
    if (metadataLeft_ == 0) {
        audioLeft_ = static_cast<std::size_t>(interval_.bytes().value());
    }
}

// uses-cert: stamp GOLD 386E-BA0F-856C-1A06
void IcyDemux::takeMetadata(std::span<const std::uint8_t>& in) noexcept
{
    const std::size_t count = std::min(metadataLeft_, in.size());
    std::ranges::copy(in.first(count), block_.begin() + blockSize_);
    in = in.subspan(count);
    blockSize_ += count;
    metadataLeft_ -= count;
    if (metadataLeft_ == 0) {
        readTitle();
        audioLeft_ = static_cast<std::size_t>(interval_.bytes().value());
    }
}

/// A block without a whole StreamTitle leaves the title as it is.
// uses-cert: stamp GOLD EB0D-83E4-2DAB-0837
void IcyDemux::readTitle() noexcept
{
    const auto written =
        titleWritten(std::string_view(block_.data(), blockSize_));
    if (!written) {
        return;
    }
    const StreamTitle read = StreamTitle::fromBytes(*written);
    if (!(read == title_)) {
        title_ = read;
        ++changes_;
    }
}

}  // namespace stream
