// uses-cert: stamp-file GOLD 5D53-EF8E-8399-59A7
/// @file
/// The DAB services as last published, safe to read from any task.
#pragma once

#include <mutex>
#include <optional>

#include "radio/dab_service_list.hpp"

namespace radio {

/// Gives the last published DAB services. A query: it uses no bus and asks
/// nothing of the radio task.
// uses-cert: stamp GOLD ED15-1D90-BBD5-6FE1
class IServiceListSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IServiceListSource() = default;

    /// A copy of about 3 KB; empty when no list is published.
    [[nodiscard]] virtual std::optional<ServiceList> catalog() const = 0;
};

/// Keeps a copy of the list for the other tasks. Only the radio task
/// publishes; any task may read.
// uses-cert: stamp GOLD 9A25-2DD3-3842-658B
class ServiceListBox final : public IServiceListSource {
public:
    /// Replaces the published list; an empty one withdraws it. The list is
    /// read where the caller keeps it and copied only into the box.
    void publish(const std::optional<ServiceList>& list);

    /// The list as last published.
    [[nodiscard]] std::optional<ServiceList> catalog() const override;

private:
    mutable std::mutex mutex_;
    std::optional<ServiceList> list_;
};

}  // namespace radio
