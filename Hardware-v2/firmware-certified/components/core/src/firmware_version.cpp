// uses-cert: stamp-file GOLD 1200-D551-17D2-DD8E
#include "core/firmware_version.hpp"

#include <charconv>
#include <system_error>

#include "core/constants.hpp"

namespace core {
namespace {

/// The three texts between the separators.
// uses-cert: stamp GOLD 77F5-49D6-DCEC-23D1
struct VersionTexts {
    std::string_view major;
    std::string_view minor;
    std::string_view patch;
};

// uses-cert: stamp GOLD DB06-58E3-188B-0671
std::expected<VersionTexts, VersionError> splitVersion(
    std::string_view text) noexcept
{
    const auto first = text.find(kVersionSeparator);
    const auto last = text.rfind(kVersionSeparator);
    if (first == std::string_view::npos || first == last) {
        return std::unexpected(VersionError::Malformed);
    }
    return VersionTexts{text.substr(0, first),
                        text.substr(first + 1, last - first - 1),
                        text.substr(last + 1)};
}

/// True for "0" followed by more digits, which SemVer 2.0 forbids.
// uses-cert: stamp GOLD AE60-91CF-0965-08AD
bool hasLeadingZero(std::string_view text) noexcept
{
    return text.size() > 1 && text.front() == '0';
}

// uses-cert: stamp GOLD D173-98DA-2D5E-0761
std::expected<VersionPart, VersionError> parsePart(
    std::string_view text) noexcept
{
    if (hasLeadingZero(text)) {
        return std::unexpected(VersionError::Malformed);
    }
    VersionPart::Rep number{};
    const char *end = text.data() + text.size();
    const auto [stop, code] = std::from_chars(text.data(), end, number);
    if (code == std::errc::invalid_argument || stop != end) {
        return std::unexpected(VersionError::Malformed);
    }
    if (code == std::errc::result_out_of_range) {
        return std::unexpected(VersionError::PartTooLarge);
    }
    return VersionPart{number};
}

// uses-cert: stamp GOLD 3958-0889-07D9-B7FB
std::expected<FirmwareVersion, VersionError> parseParts(
    const VersionTexts &texts) noexcept
{
    const auto major = parsePart(texts.major);
    const auto minor = parsePart(texts.minor);
    const auto patch = parsePart(texts.patch);
    for (const auto *part : {&major, &minor, &patch}) {
        if (!*part) {
            return std::unexpected(part->error());
        }
    }
    return FirmwareVersion{*major, *minor, *patch};
}

}  // namespace

// uses-cert: stamp GOLD EC4A-083F-55B4-FEF4
std::expected<FirmwareVersion, VersionError> FirmwareVersion::parse(
    std::string_view text) noexcept
{
    return splitVersion(text).and_then(parseParts);
}

}  // namespace core
