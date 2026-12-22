// uses-cert: stamp-file GOLD 8FD5-4157-5578-F6FA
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
// uses-cert: stamp GOLD A583-09E9-114B-38A5
struct SlideIdTag {
    /// Integer that holds the number.
    using Rep = std::uint32_t;
};

/// Number of a slide.
using SlideId = core::Id<SlideIdTag>;

/// Picture format of a slide.
enum class ImageType : std::uint8_t { Jpeg, Png };

/// The slide that is there.
// uses-cert: stamp GOLD CCA1-60DD-7D46-5CD2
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
// uses-cert: stamp GOLD 1A63-3A42-9F12-C8A9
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
