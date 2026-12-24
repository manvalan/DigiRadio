// uses-cert: stamp-file GOLD AF5F-FAA6-7E8E-6102
/// @file
/// The image file on U3, read as an image store.
#pragma once

#include <optional>

#include "radio/flash_reader.hpp"
#include "radio/image_source_choice.hpp"

namespace radio {

/// The file holds the layout of the internal store: offsets count from
/// the start of the file.
// uses-cert: stamp GOLD D8DD-D1EF-AF60-7165
class IU3Store : public IFlashReader {
public:
    /// Why the file cannot be read now; empty when it can. It never waits
    /// for a format.
    [[nodiscard]] virtual std::optional<FallbackReason> unavailability()
        const = 0;
};

}  // namespace radio
