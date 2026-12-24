// uses-cert: stamp-file GOLD 34A9-9CD3-1E4F-5F6D
/// @file
/// A value is taken once two reads in a row agree.
#pragma once

#include <optional>

namespace radio {

/// Guards a value against one corrupted block.
// uses-cert: stamp GOLD B7C2-67B5-6AD1-39BA
template <typename T>
class RdsConfirm {
public:
    /// One more read.
    // uses-cert: stamp GOLD E2A3-295D-3AC1-0E24
    void offer(const T& value) noexcept
    {
        if (candidate_ == value) {
            confirmed_ = value;
        }
        candidate_ = value;
    }

    /// The last value read twice in a row.
    // uses-cert: stamp GOLD 12DC-5C9F-BFD7-2221
    [[nodiscard]] std::optional<T> confirmed() const noexcept
    {
        return confirmed_;
    }

    /// Forgets both.
    // uses-cert: stamp GOLD 8E4C-305C-B224-6AF2
    void reset() noexcept
    {
        candidate_.reset();
        confirmed_.reset();
    }

private:
    std::optional<T> candidate_;
    std::optional<T> confirmed_;
};

}  // namespace radio
