// uses-cert: stamp-file GOLD F094-F7FA-6EA4-186F
/// @file
/// A hold that notes when it is taken and lifted.
#pragma once

#include <string>
#include <vector>

#include "svc/sound_hold_port.hpp"

namespace hold_test {

/// Notes each change of the hold; calls that change nothing are silent.
// uses-cert: stamp GOLD 3D0A-04AA-776F-0076
class FakeSoundHold final : public svc::ISoundHold {
public:
    /// The notes go to the log given, else to its own; it must outlive this.
    // uses-cert: stamp GOLD B4B6-C1FD-D36F-0DE8
    explicit FakeSoundHold(std::vector<std::string>* log = nullptr) noexcept
        : log_(log != nullptr ? log : &own_) {}

    /// Notes a taking.
    // uses-cert: stamp GOLD D0AB-DA17-F330-FE91
    void hold() noexcept override
    {
        if (!held) {
            log_->emplace_back("hold");
        }
        held = true;
    }

    /// Notes a lifting.
    // uses-cert: stamp GOLD E485-C42F-79F0-047E
    void release() noexcept override
    {
        if (held) {
            log_->emplace_back("release");
        }
        held = false;
    }

    /// Whether it is held now.
    bool held{false};

private:
    std::vector<std::string> own_{};
    std::vector<std::string>* log_;
};

}  // namespace hold_test
