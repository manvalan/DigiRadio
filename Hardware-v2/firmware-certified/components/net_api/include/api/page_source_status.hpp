// uses-cert: stamp-file GOLD EFE2-BC11-2DC4-0A95
/// @file
/// Port that tells where the radio page comes from: U3, or the copy built
/// into the firmware and why.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "api/page_source_constants.hpp"

namespace api {

/// Where the page served at / comes from.
enum class PageSource : std::uint8_t {
    /// The page file on U3, checked against its CRC.
    U3,
    /// The copy built into the firmware.
    Internal
};

/// Why the built-in copy is served.
enum class PageFallback : std::uint8_t {
    /// The page on U3 has not been read yet.
    Loading,
    /// No volume is mounted.
    NoVolume,
    /// The volume has no page file.
    NotFound,
    /// The file could not be read.
    ReadError,
    /// The envelope or the CRC of the file is wrong.
    Envelope,
    /// The file is larger than the radio accepts.
    TooLarge
};

/// What the version says about the page.
// uses-cert: stamp GOLD E062-85CF-2E72-2883
struct PageSourceView {
    /// Where the page comes from.
    PageSource source;
    /// Why the built-in copy is served; nothing for U3.
    std::optional<PageFallback> reason;
    /// The tag of the page, in hex.
    std::array<char, kPageTagChars> tag;
};

/// The source of the page now. Safe between tasks; a read changes nothing.
// uses-cert: stamp GOLD 8A1A-1CC0-9273-ED35
class IPageSourceStatus {
public:
    /// Lets the concrete port release its resources.
    virtual ~IPageSourceStatus() = default;

    /// Where the page comes from, or nothing while no part of the radio
    /// reports it.
    [[nodiscard]] virtual std::optional<PageSourceView> pageSource()
        const = 0;
};

/// Stands in while the composition reports no page source.
// uses-cert: stamp GOLD 8F62-EEE8-FC76-65A9
class NoPageSourceStatus final : public IPageSourceStatus {
public:
    /// Always nothing.
    // uses-cert: stamp GOLD 4100-594B-CFA7-7695
    [[nodiscard]] std::optional<PageSourceView> pageSource() const override
    {
        return std::nullopt;
    }
};

/// The one stand-in, for ports that do not name a source.
[[nodiscard]] const IPageSourceStatus& noPageSourceStatus() noexcept;

}  // namespace api
