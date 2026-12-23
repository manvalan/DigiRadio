// uses-cert: stamp-file GOLD A118-0268-B8FD-7BE0
/// @file
/// The original image port of the routes, bound once the job that finds it
/// exists.
#pragma once

#include "boot/original_image.hpp"

namespace composition {

/// Knows nothing until bound. Bind it before any task that reads it starts.
// uses-cert: stamp GOLD CC79-AFA1-B054-3A80
class LateOriginalImage final : public boot::IOriginalImage {
public:
    /// Forwards to the source from now on; it must outlive this port.
    // uses-cert: stamp GOLD 6AC7-7F87-7C10-2D5E
    void bind(const boot::IOriginalImage& source) noexcept
    {
        source_ = &source;
    }

    /// What the source knows.
    // uses-cert: stamp GOLD 2CF4-0DEF-9B6C-6247
    [[nodiscard]] boot::OriginalImage known() const override
    {
        return source_ == nullptr ? boot::OriginalImage{} : source_->known();
    }

private:
    const boot::IOriginalImage* source_ = nullptr;
};

}  // namespace composition
