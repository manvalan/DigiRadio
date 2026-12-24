// uses-cert: stamp-file GOLD BC9F-BEA2-8008-9D21
/// @file
/// Which copy of the images of the chip a boot uses, and why.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/store_report.hpp"

namespace radio {

/// Which copy is tried first. U3 is the main memory of the board; while it
/// reads too slowly for a boot, the copy in the flash of the ESP32 comes
/// first and U3 keeps the second, verified copy.
enum class SourcePriority : std::uint8_t {
    /// The store in the flash of the ESP32, then U3.
    InternalFirst,
    /// The file on U3, then the store in the flash of the ESP32.
    U3First,
};

/// Where the images of a boot come from.
enum class ImageSourceKind : std::uint8_t {
    /// The file on the external flash U3.
    U3,
    /// The store in the flash of the ESP32.
    Internal,
};

/// Why the copy on U3 is not the one in use.
enum class FallbackReason : std::uint8_t {
    /// The internal copy comes first.
    Priority,
    /// No volume is mounted, also while one is formatted.
    NotMounted,
    /// The volume holds no image file.
    FileMissing,
    /// The file has no valid header.
    HeaderBad,
    /// An image of the file does not have its CRC.
    CrcBad,
    /// The file could not be read.
    ReadFailed,
};

/// The copy in use. Only the internal copy carries a reason, so a choice
/// of U3 with a reason cannot be built.
// uses-cert: stamp GOLD 3545-BC29-F9E5-E691
class SourceChoice {
public:
    /// The images come from U3.
    // uses-cert: stamp GOLD 2CAB-441B-01C5-EE16
    [[nodiscard]] static constexpr SourceChoice u3() noexcept
    {
        return SourceChoice{ImageSourceKind::U3, std::nullopt};
    }

    /// The images come from the internal store, for this reason.
    // uses-cert: stamp GOLD ED46-9A30-8902-103F
    [[nodiscard]] static constexpr SourceChoice internal(
        FallbackReason why) noexcept
    {
        return SourceChoice{ImageSourceKind::Internal, why};
    }

    /// Where the images come from.
    // uses-cert: stamp GOLD 1341-B2C2-E43D-D66E
    [[nodiscard]] constexpr ImageSourceKind kind() const noexcept
    {
        return kind_;
    }

    /// Why U3 is not used; empty when it is.
    // uses-cert: stamp GOLD 5FE0-853C-7C1A-EEE1
    [[nodiscard]] constexpr std::optional<FallbackReason> reason()
        const noexcept
    {
        return reason_;
    }

    [[nodiscard]] constexpr bool operator==(const SourceChoice&) const
        noexcept = default;

private:
    // uses-cert: stamp GOLD 5601-7E84-344D-C742
    constexpr SourceChoice(ImageSourceKind kind,
                           std::optional<FallbackReason> why) noexcept
        : kind_{kind}, reason_{why}
    {
    }

    ImageSourceKind kind_;
    std::optional<FallbackReason> reason_;
};

/// The copy in use and what its store holds.
// uses-cert: stamp GOLD 5388-AEFE-6829-ACBE
struct ImagesReport {
    /// Where the images come from.
    SourceChoice source;
    /// The store of that copy.
    StoreReport store{};
};

}  // namespace radio
