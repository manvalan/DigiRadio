// uses-cert: stamp-file GOLD 8D08-A427-1E97-2BF8
/// @file
/// Port to the slide received over DAB, given by the owner of its memory.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "api/port_failure.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"

namespace api {

/// Family of the numbers that tell one slide from the next.
// uses-cert: stamp GOLD D6E5-D602-0CBA-AAC7
struct SlideIdTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};

/// Number of a slide.
using SlideId = core::Id<SlideIdTag>;

/// Picture format of a slide.
enum class ImageType : std::uint8_t { Jpeg, Png };

/// The slide that is there.
// uses-cert: stamp GOLD 0C94-86E9-9301-9546
struct SlideInfo {
    /// Its number.
    SlideId id{0};
    /// Its format.
    ImageType type = ImageType::Jpeg;
    /// Its length.
    core::Size<core::bytes> size{0};
};

/// The last slide of the playing service. Both methods answer from memory
/// within kPortReplyTimeoutMs and change nothing: reading does not renew
/// the slide.
// uses-cert: stamp GOLD 0393-AC7C-B28B-6770
class ISlideStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~ISlideStore() = default;

    /// The slide that is there; NotFound when there is none.
    [[nodiscard]] virtual std::expected<SlideInfo, PortFailure> current()
        const = 0;

    /// Copies the bytes of the slide from the offset into the buffer and
    /// says how many. NotFound when that slide is gone.
    [[nodiscard]] virtual std::expected<core::Size<core::bytes>, PortFailure>
    read(SlideId slide, core::Size<core::bytes> offset,
         std::span<std::byte> out) const = 0;
};

}  // namespace api
