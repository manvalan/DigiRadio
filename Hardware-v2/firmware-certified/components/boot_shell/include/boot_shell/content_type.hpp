// uses-cert: stamp-file GOLD 4D41-D199-C2A9-8656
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
// uses-cert: stamp GOLD 874D-B230-BBF4-F893
class HeaderField {
public:
    /// Makes a header of a name and a value with static storage.
    // uses-cert: stamp GOLD C273-31B0-3354-624C
    consteval HeaderField(const char* name, const char* value) noexcept
        : name_(name), value_(value)
    {
    }

    /// Name of the header.
    // uses-cert: stamp GOLD 5306-E6B1-2147-AC13
    [[nodiscard]] constexpr const char* name() const noexcept
    {
        return name_;
    }

    /// Value of the header.
    // uses-cert: stamp GOLD 0F1F-2420-54AE-8FD6
    [[nodiscard]] constexpr const char* value() const noexcept
    {
        return value_;
    }

private:
    const char* name_;
    const char* value_;
};

}  // namespace boot_shell
