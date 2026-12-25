// uses-cert: stamp-file GOLD 407F-E198-6A80-ED29
/// @file
/// Port that asks about the standby and cannot change it.
#pragma once

namespace svc {

/// The read-only side of the standby.
// uses-cert: stamp GOLD 4059-0147-16A8-DDF4
class IStandbyView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IStandbyView() = default;

    /// True while some actor keeps the output shut in standby; any task may
    /// ask and none waits.
    [[nodiscard]] virtual bool held() const = 0;
};

}  // namespace svc
