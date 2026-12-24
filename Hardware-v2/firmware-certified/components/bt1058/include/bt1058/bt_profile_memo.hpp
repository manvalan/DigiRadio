// uses-cert: stamp-file GOLD 464F-6709-A21C-397A
/// @file
/// Where the value PROFILE had before the firmware wrote it is kept.
#pragma once

#include <expected>
#include <string>
#include <string_view>

namespace bt1058 {

/// Why the value could not be kept.
enum class BtMemoError {
    /// The storage did not take it.
    Storage,
};

/// The first value of PROFILE ever replaced, so that it can be put back.
// uses-cert: stamp GOLD 7904-33BE-9683-BE59
class IBtProfileMemo {
public:
    virtual ~IBtProfileMemo() = default;

    /// Keeps the value, durably, unless one is kept already.
    [[nodiscard]] virtual std::expected<void, BtMemoError> keep(
        std::string_view value) = 0;

    /// The value kept; empty when there is none or it cannot be read.
    [[nodiscard]] virtual std::string kept() const = 0;
};

}  // namespace bt1058
