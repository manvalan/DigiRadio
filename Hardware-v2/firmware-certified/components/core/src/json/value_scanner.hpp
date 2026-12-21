// uses-cert: stamp-file GOLD A130-8E88-31DE-7A17
/// @file
/// Recursive descent over one value, bounded by the limits.
#pragma once

#include <cstdint>
#include <string_view>

#include "scan.hpp"

namespace core::json::detail {

/// What follows an item of a container.
enum class After : std::uint8_t {
    /// One more item.
    Another,
    /// The end of the container.
    End
};

/// Counts one open container for as long as it lives.
// uses-cert: stamp GOLD 2A87-3B2B-0C87-88C7
class OpenContainer {
public:
    /// Adds the container to the count, which must outlive this.
    // uses-cert: stamp GOLD DFE0-5A50-B571-420D
    explicit OpenContainer(std::uint8_t &open) noexcept : open_(open)
    {
        ++open_;
    }

    /// Takes it off again.
    // uses-cert: stamp GOLD 35FE-68F3-D4C9-593B
    ~OpenContainer() { --open_; }

    /// A copy would take the same container off twice.
    OpenContainer(const OpenContainer &) = delete;

    /// For the same reason it cannot be assigned.
    OpenContainer &operator=(const OpenContainer &) = delete;

private:
    std::uint8_t &open_;
};

/// Reads values from the front of a text. The recursion is as deep as the
/// containers that are open, which the depth limit bounds.
// uses-cert: stamp GOLD 837D-1745-E74B-ECD4
class ValueScanner {
public:
    /// Scanner at the start of a text; the limits must outlive it.
    // uses-cert: stamp GOLD 98CD-F75C-EB42-C821
    ValueScanner(std::string_view text, const Limits &limits) noexcept
        : rest_(text), limits_(limits)
    {
    }

    /// Moves past one value.
    [[nodiscard]] Step value();

    /// The text still to be read.
    // uses-cert: stamp GOLD 1A86-C721-4177-47ED
    [[nodiscard]] std::string_view rest() const noexcept { return rest_; }

private:
    /// Moves past an object or an array that ends with the given token.
    Step container(char close);

    /// Moves past the items and the closing token.
    Step items(char close);

    /// Moves past one item; written holds the container from its first
    /// member on.
    Step item(char close, std::string_view written);

    /// Moves past one member of an object.
    Step member(std::string_view written);

    /// Moves past what follows an item.
    std::expected<After, SyntaxError> afterItem(char close);

    std::string_view rest_;
    const Limits &limits_;
    std::uint8_t open_{0};
};

}  // namespace core::json::detail
