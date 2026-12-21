// uses-cert: stamp-file GOLD 280C-F9AC-525B-0857
#include "core/firmware_version.hpp"

#include <charconv>
#include <system_error>

#include "core/constants.hpp"

namespace core {
namespace {

/// The three texts between the separators.
// uses-cert: stamp GOLD 2204-8922-C985-8979
struct VersionTexts {
    std::string_view major;
    std::string_view minor;
    std::string_view patch;
};

// uses-cert: stamp GOLD 5E1A-E5DB-B667-2162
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

// uses-cert: stamp GOLD 16C4-AF26-3901-A93E
std::expected<VersionPart, VersionError> parsePart(
    std::string_view text) noexcept
{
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

// uses-cert: stamp GOLD EA25-73A3-3ABB-7926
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

// uses-cert: stamp GOLD C6EC-D713-517D-5022
std::expected<FirmwareVersion, VersionError> FirmwareVersion::parse(
    std::string_view text) noexcept
{
    return splitVersion(text).and_then(parseParts);
}

}  // namespace core
