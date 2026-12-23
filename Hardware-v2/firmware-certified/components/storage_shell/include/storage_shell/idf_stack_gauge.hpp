// uses-cert: stamp-file GOLD FA79-C9C2-7C91-2790
/// @file
/// The stack figure of FreeRTOS. Compiled for the target only.
#pragma once

#include "storage/stack_gauge.hpp"

namespace storage_shell {

/// storage::IStackGauge over uxTaskGetStackHighWaterMark.
// uses-cert: stamp GOLD DE5D-A6D7-751D-6518
class IdfStackGauge final : public storage::IStackGauge {
public:
    [[nodiscard]] core::Size<core::bytes> ownLeastFree() const override;
};

}  // namespace storage_shell
