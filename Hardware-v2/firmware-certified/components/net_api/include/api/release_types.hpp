// uses-cert: stamp-file GOLD F70A-F5C2-21E1-1486
/// @file
/// The checked values that describe a release: each one can only be built
/// from text or bytes that pass its rules.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "api/release_constants.hpp"
#include "core/ids.hpp"

namespace api {

/// A SHA-256 that identifies an image: of the whole file, or the one
/// appended to it.
// uses-cert: stamp GOLD 438F-972C-5D99-ED8E
class ImageDigest {
public:
    /// The digest of these 32 bytes.
    // uses-cert: stamp GOLD 08E0-E763-5804-1900
    explicit ImageDigest(const core::Sha256Digest& digest) noexcept
        : digest_(digest)
    {
    }

    /// The digest written by exactly 64 lowercase hexadecimal digits.
    [[nodiscard]] static std::optional<ImageDigest> fromHex(
        std::string_view text);

    /// The 64 lowercase hexadecimal digits.
    [[nodiscard]] std::string hex() const;

    /// The 32 bytes.
    // uses-cert: stamp GOLD FBF6-1DB6-92FC-B6FE
    [[nodiscard]] const core::Sha256Digest& digest() const noexcept
    {
        return digest_;
    }

    /// Same bytes.
    [[nodiscard]] bool operator==(const ImageDigest&) const = default;

private:
    core::Sha256Digest digest_;
};

/// True when the text has 1 to maxChars printable ASCII characters.
[[nodiscard]] bool isPrintableName(std::string_view text,
                                   std::size_t maxChars);

/// A short printable name, of the family and the length given by Tag.
// uses-cert: stamp GOLD A8DB-A562-D79F-C244
template <typename Tag>
class PrintableName {
public:
    /// The name of the text, unless it breaks the rules of the family.
    // uses-cert: stamp GOLD 2B10-0983-7A41-C044
    [[nodiscard]] static std::optional<PrintableName> make(
        std::string_view text)
    {
        if (!isPrintableName(text, Tag::kMaxChars)) {
            return std::nullopt;
        }
        return PrintableName(std::string(text));
    }

    /// The text of the name.
    // uses-cert: stamp GOLD D7C9-8A29-5CD4-2B7E
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same text.
    [[nodiscard]] bool operator==(const PrintableName&) const = default;

private:
    /// Keeps a text already checked by make().
    // uses-cert: stamp GOLD 7457-72D6-3857-D822
    explicit PrintableName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// Family of the image versions.
// uses-cert: stamp GOLD E379-2BB7-9D05-21CC
struct VersionTag {
    /// Longest version.
    static constexpr std::size_t kMaxChars = kImageVersionMaxChars;
};

/// Family of the project names.
// uses-cert: stamp GOLD A598-25E8-E8BB-3BFF
struct ProjectTag {
    /// Longest project name.
    static constexpr std::size_t kMaxChars = kProjectNameMaxChars;
};

/// The version of an image, as its app descriptor names it.
using ImageVersion = PrintableName<VersionTag>;

/// The project of an image, as its app descriptor names it.
using ProjectName = PrintableName<ProjectTag>;

/// The boards a release can be built for.
enum class BoardModel : std::uint8_t { DigiRadioV2 };

/// The name of the board in the manifest and in the version answer.
[[nodiscard]] std::string_view boardName(BoardModel board) noexcept;

/// The board of a name.
[[nodiscard]] std::optional<BoardModel> boardOfName(std::string_view name);

/// An HTTPS URL of the project site. No other host, scheme, user or port
/// can be built, nor a path that climbs out of its folder.
// uses-cert: stamp GOLD 9C6C-47BB-BE63-53C9
class SiteUrl {
public:
    /// Any path of the site.
    [[nodiscard]] static std::optional<SiteUrl> make(std::string_view text);

    /// A file of the release folder.
    [[nodiscard]] static std::optional<SiteUrl> ofRelease(
        std::string_view text);

    /// Where the release manifest is published.
    [[nodiscard]] static SiteUrl manifest();

    /// The whole URL.
    // uses-cert: stamp GOLD EFEB-5B52-7529-1263
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same URL.
    [[nodiscard]] bool operator==(const SiteUrl&) const = default;

private:
    /// Keeps a URL already checked by make().
    // uses-cert: stamp GOLD 870C-8A41-65FD-9250
    explicit SiteUrl(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

}  // namespace api
