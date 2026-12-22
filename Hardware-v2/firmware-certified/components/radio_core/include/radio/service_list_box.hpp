// uses-cert: stamp-file GOLD 4A89-B298-C41F-B6D0
/// @file
/// The DAB services as last published, safe to read from any task.
#pragma once

#include <mutex>
#include <optional>

#include "radio/dab_service_list.hpp"

namespace radio {

/// Gives the last published DAB services. A query: it uses no bus and asks
/// nothing of the radio task.
// uses-cert: stamp GOLD 5465-C21F-00C6-422B
class IServiceListSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IServiceListSource() = default;

    /// A copy of about 2 KB; empty when no list is published.
    [[nodiscard]] virtual std::optional<ServiceList> catalog() const = 0;
};

/// Keeps a copy of the list for the other tasks. Only the radio task
/// publishes; any task may read.
// uses-cert: stamp GOLD 532F-BCA6-D470-1411
class ServiceListBox final : public IServiceListSource {
public:
    /// Replaces the published list; an empty one withdraws it.
    void publish(const std::optional<ServiceList>& list);

    /// The list as last published.
    [[nodiscard]] std::optional<ServiceList> catalog() const override;

private:
    mutable std::mutex mutex_;
    std::optional<ServiceList> list_;
};

}  // namespace radio
