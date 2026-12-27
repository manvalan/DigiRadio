// uses-cert: stamp-file GOLD 181B-3F6B-3176-F535
/// @file
/// The DAB services as last published, safe to read from any task.
#pragma once

#include <mutex>
#include <optional>

#include "radio/dab_service_list.hpp"

namespace radio {

/// Gives the last published DAB services. A query: it uses no bus and asks
/// nothing of the radio task.
// uses-cert: stamp GOLD 78C4-C448-DA6E-1A4D
class IServiceListSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IServiceListSource() = default;

    /// A copy of about 3 KB; empty when no list is published.
    [[nodiscard]] virtual std::optional<ServiceList> catalog() const = 0;

    /// Whether a list with at least one service is published: a play
    /// needs no new list then. Copies nothing, so any task may ask it
    /// on a small stack.
    [[nodiscard]] virtual bool hasServices() const = 0;
};

/// Keeps a copy of the list for the other tasks. Only the radio task
/// publishes; any task may read.
// uses-cert: stamp GOLD 1BE6-B59D-FE21-AC37
class ServiceListBox final : public IServiceListSource {
public:
    /// Replaces the published list; an empty one withdraws it. The list is
    /// read where the caller keeps it and copied only into the box.
    void publish(const std::optional<ServiceList>& list);

    /// The list as last published.
    [[nodiscard]] std::optional<ServiceList> catalog() const override;

    /// Whether the list as last published has a service.
    [[nodiscard]] bool hasServices() const override;

private:
    mutable std::mutex mutex_;
    std::optional<ServiceList> list_;
};

}  // namespace radio
