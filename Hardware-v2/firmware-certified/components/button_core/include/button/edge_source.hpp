// uses-cert: stamp-file GOLD 51CC-0393-C78B-C023
/// @file
/// Where the edges of the button come from, after it has been armed.
#pragma once

#include <span>

#include "button/button_constants.hpp"
#include "button/button_types.hpp"
#include "platform/platform_error.hpp"

namespace button {

/// The edges the interrupt of the button collects.
// uses-cert: stamp GOLD BD22-306E-C160-0927
class IEdgeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IEdgeSource() = default;

    /// Starts collecting edges; before it, none is collected.
    [[nodiscard]] virtual platform::PlatformStatus arm() = 0;

    /// Takes the edges collected since the last call, oldest first.
    [[nodiscard]] virtual EdgeBatch drain(
        std::span<Edge, kEdgeSlots> out) noexcept = 0;

protected:
    /// Only concrete sources are built; a source is not copied.
    IEdgeSource() = default;
    IEdgeSource(const IEdgeSource&) = delete;
    IEdgeSource& operator=(const IEdgeSource&) = delete;
};

}  // namespace button
