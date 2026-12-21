// uses-cert: stamp-file GOLD 71C6-3AD2-6B32-8702
/// @file
/// Storage of a secret text.

#include "boot/secret.hpp"

#include <utility>

namespace boot {

// uses-cert: stamp GOLD CABC-CBAB-5713-E448
Secret::Secret(std::string value) noexcept : value_(std::move(value)) {}

// uses-cert: stamp GOLD 3CBD-BBFA-016D-45AA
std::string_view Secret::reveal() const noexcept
{
    return value_;
}

}  // namespace boot
