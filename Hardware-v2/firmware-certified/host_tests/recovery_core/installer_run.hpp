// uses-cert: stamp-file GOLD D6BB-8744-2B85-5F9C
/// @file
/// One installer run to its end.
#pragma once

#include <optional>

#include <gtest/gtest.h>

#include "recovery/recovery_installer.hpp"
#include "recovery_test_constants.hpp"

namespace recovery_test {

/// Moves until the installation is done or refused, and says which refusal.
// uses-cert: stamp GOLD 22E8-2614-EE9D-C977
inline std::optional<recovery::InstallRefusal> run(
    recovery::RecoveryInstaller& installer)
{
    for (std::size_t made = 0; made < kTickLimit; ++made) {
        const auto moved = installer.tick();
        if (!moved) {
            return moved.error();
        }
        if (*moved == recovery::InstallStage::Done) {
            return std::nullopt;
        }
    }
    ADD_FAILURE() << "no end";
    return std::nullopt;
}

}  // namespace recovery_test
