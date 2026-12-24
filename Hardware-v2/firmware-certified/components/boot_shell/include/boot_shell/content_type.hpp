// uses-cert: stamp-file GOLD E922-E798-EBC6-7CE3
/// @file
/// The type of a response body and the headers a response may carry.
#pragma once

#include <cstdint>

namespace boot_shell {

/// What a response body holds.
enum class ContentType : std::uint8_t {
    Json,
    Html,
    OctetStream,
    Jpeg,
    Png
};

/// One response header. The ESP-IDF server keeps the two pointers until the
/// response is sent, so a field can only be made of text with static
/// storage: the constructor runs at compile time, where the address of a
/// local or of an allocation is not a permitted result.
// uses-cert: stamp GOLD 0749-DF8F-0B55-41CE
class HeaderField {
public:
    /// Makes a header of a name and a value with static storage.
    // uses-cert: stamp GOLD 3869-5DDF-68F7-D438
    consteval HeaderField(const char* name, const char* value) noexcept
        : name_(name), value_(value)
    {
    }

    /// Name of the header.
    // uses-cert: stamp GOLD 5705-485D-CB24-A585
    [[nodiscard]] constexpr const char* name() const noexcept
    {
        return name_;
    }

    /// Value of the header.
    // uses-cert: stamp GOLD FDF3-698E-3C0B-7075
    [[nodiscard]] constexpr const char* value() const noexcept
    {
        return value_;
    }

private:
    const char* name_;
    const char* value_;
};

}  // namespace boot_shell
