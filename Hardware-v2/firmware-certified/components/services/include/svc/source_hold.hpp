// uses-cert: stamp-file GOLD 8A69-B35D-3CD4-81AB
/// @file
/// Port that keeps the source still while something is done to its sound.
#pragma once

#include <mutex>

#include "svc/audio_source.hpp"

namespace svc {

/// The source cannot change while this object lives.
// uses-cert: stamp GOLD 7155-9B94-E631-2243
struct SourceHold {
    /// The lock of the owner of the source.
    std::unique_lock<std::mutex> lock;
    /// The chosen source.
    AudioSource current;
    /// The radio band last selected.
    AudioSource lastRadio;
};

/// Holds the source for a short while.
// uses-cert: stamp GOLD EE3E-1AFB-3587-5068
class ISourceHold {
public:
    /// Lets the concrete holder release its resources.
    virtual ~ISourceHold() = default;

    /// Waits for a change under way, then holds the source. The holder must
    /// not call the owner while it keeps the result.
    [[nodiscard]] virtual SourceHold hold() = 0;
};

}  // namespace svc
