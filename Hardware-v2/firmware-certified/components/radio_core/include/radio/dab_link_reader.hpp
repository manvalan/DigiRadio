// uses-cert: stamp-file GOLD 2811-4317-B985-FD6D
/// @file
/// Reads the linking of the service on air from the chip.
#pragma once

#include <array>
#include <cstdint>

#include "radio/dab_link_store.hpp"
#include "radio/linking_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// Commands 0xB7, 0xC1 and 0xBF. About 1 KB: keep it static.
// uses-cert: stamp GOLD D5FD-08DD-C52E-DC58
class DabLinkReader {
public:
    /// Asks for the linking events (property 0xB300) and reads what the
    /// chip has of the service into the store.
    [[nodiscard]] RadioStatus read(TunerLink& link, DabServiceId service,
                                   DabLinkStore& store);

private:
    std::array<std::uint8_t, kLinkReplyBytes> buffer_{};
};

}  // namespace radio
