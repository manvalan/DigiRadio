// uses-cert: stamp-file GOLD 8D6F-375F-704C-7EA4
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
// uses-cert: stamp GOLD EAE6-C761-3887-247A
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
// uses-cert: stamp GOLD 5404-62B8-874C-FB2C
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
// uses-cert: stamp GOLD EE8B-930B-03F5-CDC5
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
// uses-cert: stamp GOLD 4FB3-1D47-DF1B-96F9
bool isSitePath(std::string_view path)
{
    return std::ranges::all_of(path, isPathCharacter) &&
           path.find(kParentSegment) == std::string_view::npos;
}

}  // namespace

// uses-cert: stamp GOLD F555-6C17-1CF6-2EED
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

// uses-cert: stamp GOLD A509-A94A-D343-5720
std::string ImageDigest::hex() const
{
    std::string text;
    for (const std::uint8_t byte : digest_.bytes()) {
        text += kHexDigits[byte / kHexBase];
        text += kHexDigits[byte % kHexBase];
    }
    return text;
}

// uses-cert: stamp GOLD 79B4-81AF-8820-CE89
bool isPrintableName(std::string_view text, std::size_t maxChars)
{
    const auto printable = [](char character) {
        return character >= kFirstPrintable && character <= kLastPrintable;
    };
    return !text.empty() && text.size() <= maxChars &&
           std::ranges::all_of(text, printable);
}

// uses-cert: stamp GOLD 3BB3-07A2-0E48-4246
std::string_view boardName(BoardModel) noexcept
{
    return kBoardDigiRadioV2;
}

// uses-cert: stamp GOLD 103B-9B8E-267A-F79D
std::optional<BoardModel> boardOfName(std::string_view name)
{
    if (name != kBoardDigiRadioV2) {
        return std::nullopt;
    }
    return BoardModel::DigiRadioV2;
}

// uses-cert: stamp GOLD B054-710E-3498-7BC3
std::optional<SiteUrl> SiteUrl::make(std::string_view text)
{
    if (!text.starts_with(kSiteOrigin) ||
        !isSitePath(text.substr(kSiteOrigin.size()))) {
        return std::nullopt;
    }
    return SiteUrl(std::string(text));
}

// uses-cert: stamp GOLD 5CA6-2ACD-3E7E-2885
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

// uses-cert: stamp GOLD 7252-C369-B038-A7A1
SiteUrl SiteUrl::manifest()
{
    return SiteUrl(std::string(kManifestUrl));
}

}  // namespace api
