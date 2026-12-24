// uses-cert: stamp-file GOLD A06E-BE27-B6A5-9EC2
/// @file
/// Storage of a secret text.

#include "boot/secret.hpp"

#include <utility>

namespace boot {

// uses-cert: stamp GOLD 7530-407A-1F05-3785
Secret::Secret(std::string value) noexcept : value_(std::move(value)) {}

// uses-cert: stamp GOLD 2CA5-F532-0F2B-9A67
std::string_view Secret::reveal() const noexcept
{
    return value_;
}

}  // namespace boot
