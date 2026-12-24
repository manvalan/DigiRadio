// uses-cert: stamp-file GOLD 17E3-1AB7-CC83-E457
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
// uses-cert: stamp GOLD C9BD-EDAB-1521-8E53
class OpenContainer {
public:
    /// Adds the container to the count, which must outlive this.
    // uses-cert: stamp GOLD 2FF0-8223-D14A-E5E7
    explicit OpenContainer(std::uint8_t &open) noexcept : open_(open)
    {
        ++open_;
    }

    /// Takes it off again.
    // uses-cert: stamp GOLD 303E-95E3-209C-DB20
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
// uses-cert: stamp GOLD 9B52-5A48-12F1-DD18
class ValueScanner {
public:
    /// Scanner at the start of a text; the limits must outlive it.
    // uses-cert: stamp GOLD 78DA-F3FB-5CB3-33E0
    ValueScanner(std::string_view text, const Limits &limits) noexcept
        : rest_(text), limits_(limits)
    {
    }

    /// Moves past one value.
    [[nodiscard]] Step value();

    /// The text still to be read.
    // uses-cert: stamp GOLD E878-EC54-6555-9090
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
