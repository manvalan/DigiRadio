// uses-cert: stamp-file GOLD 6C43-7ACE-58DC-2615
/// @file
/// The rules of the values of a release.

#include "api/release_types.hpp"

#include <algorithm>
#include <array>

#include "api/api_constants.hpp"
#include "api/sound_constants.hpp"

namespace api {

namespace {

/// The value of a lowercase hexadecimal digit, or nothing.
// uses-cert: stamp GOLD D28E-244C-314E-DE17
std::optional<std::uint8_t> digitValue(char digit)
{
    const std::string_view digits{kHexDigits};
    const std::size_t value = digits.find(digit);
    if (value == std::string_view::npos) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(value);
}

/// The byte written by two lowercase hexadecimal digits.
// uses-cert: stamp GOLD 9A29-F1A9-D4CC-A12B
std::optional<std::uint8_t> byteValue(std::string_view pair)
{
    const auto high = digitValue(pair.front());
    const auto low = digitValue(pair.back());
    if (!high || !low) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>((*high * kHexBase) + *low);
}

/// True for a character a path of the site may hold.
// uses-cert: stamp GOLD 6041-EE05-C6FC-1624
bool isPathCharacter(char character)
{
    const bool letter = (character >= 'a' && character <= 'z') ||
                        (character >= 'A' && character <= 'Z');
    const bool digit =
        std::string_view(kDigits).find(character) != std::string_view::npos;
    return letter || digit ||
           kSitePathMarks.find(character) != std::string_view::npos;
}

/// True for a path that stays on the site and climbs out of no folder.
// uses-cert: stamp GOLD 0064-6DB0-8345-96B6
bool isSitePath(std::string_view path)
{
    return std::ranges::all_of(path, isPathCharacter) &&
           path.find(kParentSegment) == std::string_view::npos;
}

}  // namespace

// uses-cert: stamp GOLD C315-9FFC-43D6-02B6
std::optional<ImageDigest> ImageDigest::fromHex(std::string_view text)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    if (text.size() != raw.size() * kDigitsPerByte) {
        return std::nullopt;
    }
    for (std::size_t index = 0; index < raw.size(); ++index) {
        const auto byte = byteValue(
            text.substr(index * kDigitsPerByte, kDigitsPerByte));
        if (!byte) {
            return std::nullopt;
        }
        raw[index] = *byte;
    }
    return ImageDigest{core::Sha256Digest{raw}};
}

// uses-cert: stamp GOLD A7FA-11B8-4F60-9562
std::string ImageDigest::hex() const
{
    std::string text;
    for (const std::uint8_t byte : digest_.bytes()) {
        text += kHexDigits[byte / kHexBase];
        text += kHexDigits[byte % kHexBase];
    }
    return text;
}

// uses-cert: stamp GOLD 2C72-25AA-DE6A-9424
bool isPrintableName(std::string_view text, std::size_t maxChars)
{
    const auto printable = [](char character) {
        return character >= kFirstPrintable && character <= kLastPrintable;
    };
    return !text.empty() && text.size() <= maxChars &&
           std::ranges::all_of(text, printable);
}

// uses-cert: stamp GOLD FBDE-785A-BEAF-6DEA
std::string_view boardName(BoardModel) noexcept
{
    return kBoardDigiRadioV2;
}

// uses-cert: stamp GOLD 3041-6AB1-8A26-F4DE
std::optional<BoardModel> boardOfName(std::string_view name)
{
    if (name != kBoardDigiRadioV2) {
        return std::nullopt;
    }
    return BoardModel::DigiRadioV2;
}

// uses-cert: stamp GOLD D7AB-5C41-7785-9E2F
std::optional<SiteUrl> SiteUrl::make(std::string_view text)
{
    if (!text.starts_with(kSiteOrigin) ||
        !isSitePath(text.substr(kSiteOrigin.size()))) {
        return std::nullopt;
    }
    return SiteUrl(std::string(text));
}

// uses-cert: stamp GOLD CF7B-5881-D5C6-3E94
std::optional<SiteUrl> SiteUrl::ofRelease(std::string_view text)
{
    const std::size_t folder = kSiteOrigin.size() - 1;
    const std::size_t file = folder + kReleaseFolder.size();
    if (text.size() <= file ||
        text.substr(folder, kReleaseFolder.size()) != kReleaseFolder) {
        return std::nullopt;
    }
    return make(text);
}

// uses-cert: stamp GOLD 7565-6F78-5D87-E7A7
SiteUrl SiteUrl::manifest()
{
    return SiteUrl(std::string(kManifestUrl));
}

}  // namespace api
