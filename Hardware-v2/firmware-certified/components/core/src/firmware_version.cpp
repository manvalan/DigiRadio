// uses-cert: stamp-file GOLD CD55-6E97-322B-2959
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

/// True for "0" followed by more digits, which SemVer 2.0 forbids.
// uses-cert: stamp GOLD 2554-678E-CC86-2A3D
bool hasLeadingZero(std::string_view text) noexcept
{
    return text.size() > 1 && text.front() == '0';
}

// uses-cert: stamp GOLD 7A41-F20C-ABC9-0AF4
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
