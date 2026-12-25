// uses-cert: stamp-file GOLD 0A3E-38F6-9838-1601
/// @file
/// The image file on U3, read as an image store.
#pragma once

#include <optional>

#include "radio/flash_reader.hpp"
#include "radio/image_source_choice.hpp"

namespace radio {

/// The file holds the layout of the internal store: offsets count from
/// the start of the file.
// uses-cert: stamp GOLD 69AC-D1F0-AB44-676A
class IU3Store : public IFlashReader {
public:
    /// Why the file cannot be read now; empty when it can. It never waits
    /// for a format.
    [[nodiscard]] virtual std::optional<FallbackReason> unavailability()
        const = 0;
};

}  // namespace radio
