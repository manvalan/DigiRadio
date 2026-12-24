// uses-cert: stamp-file GOLD F512-A852-54F6-9F78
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
// uses-cert: stamp GOLD FD82-D890-D333-DB6B
class ImageDigest {
public:
    /// The digest of these 32 bytes.
    // uses-cert: stamp GOLD 3CFD-893F-9B1D-7134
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
    // uses-cert: stamp GOLD AA72-70AA-BFD5-5CF5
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
// uses-cert: stamp GOLD CBA8-9725-08DD-6AA8
template <typename Tag>
class PrintableName {
public:
    /// The name of the text, unless it breaks the rules of the family.
    // uses-cert: stamp GOLD 8719-4048-77C1-BC6B
    [[nodiscard]] static std::optional<PrintableName> make(
        std::string_view text)
    {
        if (!isPrintableName(text, Tag::kMaxChars)) {
            return std::nullopt;
        }
        return PrintableName(std::string(text));
    }

    /// The text of the name.
    // uses-cert: stamp GOLD 58BD-1E16-CCC0-1A67
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same text.
    [[nodiscard]] bool operator==(const PrintableName&) const = default;

private:
    /// Keeps a text already checked by make().
    // uses-cert: stamp GOLD F8D6-7113-7EE4-75A9
    explicit PrintableName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// Family of the image versions.
// uses-cert: stamp GOLD 6A20-3BC9-00C7-7FB0
struct VersionTag {
    /// Longest version.
    static constexpr std::size_t kMaxChars = kImageVersionMaxChars;
};

/// Family of the project names.
// uses-cert: stamp GOLD 4E56-6039-BFEC-F2F7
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
// uses-cert: stamp GOLD 096B-4A63-7301-AE49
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
    // uses-cert: stamp GOLD B35F-4C57-57A6-6F46
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

    /// Same URL.
    [[nodiscard]] bool operator==(const SiteUrl&) const = default;

private:
    /// Keeps a URL already checked by make().
    // uses-cert: stamp GOLD 4DC9-57EC-5387-1201
    explicit SiteUrl(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

}  // namespace api
