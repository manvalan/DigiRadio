// uses-cert: stamp-file GOLD 128E-4F8E-54AB-360A
/// @file
/// A value is taken once two reads in a row agree.
#pragma once

#include <optional>

namespace radio {

/// Guards a value against one corrupted block.
// uses-cert: stamp GOLD C31D-E5CA-66E7-8F36
template <typename T>
class RdsConfirm {
public:
    /// One more read.
    // uses-cert: stamp GOLD C451-1B95-5E0D-120F
    void offer(const T& value) noexcept
    {
        if (candidate_ == value) {
            confirmed_ = value;
        }
        candidate_ = value;
    }

    /// The last value read twice in a row.
    // uses-cert: stamp GOLD 4AC9-79B3-FDDB-32E9
    [[nodiscard]] std::optional<T> confirmed() const noexcept
    {
        return confirmed_;
    }

    /// Forgets both.
    // uses-cert: stamp GOLD 077B-2D85-6714-5671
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
