// uses-cert: stamp-file GOLD 5475-7254-AE48-90CD
/// @file
/// Port that keeps the source still while something is done to its sound.
#pragma once

#include <mutex>

#include "svc/audio_source.hpp"

namespace svc {

/// The source cannot change while this object lives.
// uses-cert: stamp GOLD F423-04D8-3939-D0E8
struct SourceHold {
    /// The lock of the owner of the source.
    std::unique_lock<std::mutex> lock;
    /// The chosen source.
    AudioSource current;
    /// The radio band last selected.
    AudioSource lastRadio;
};

/// Holds the source for a short while.
// uses-cert: stamp GOLD C135-B3A8-6F71-F981
class ISourceHold {
public:
    /// Lets the concrete holder release its resources.
    virtual ~ISourceHold() = default;

    /// Waits for a change under way, then holds the source. The holder must
    /// not call the owner while it keeps the result.
    [[nodiscard]] virtual SourceHold hold() = 0;
};

}  // namespace svc
