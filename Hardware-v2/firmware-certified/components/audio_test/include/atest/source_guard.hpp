// uses-cert: stamp-file GOLD 02AB-9AC5-5797-D32B
/// @file
/// Stops a test source however the step that started it ends.
#pragma once

#include <utility>

namespace atest {

/// Calls stop when it goes out of scope.
// uses-cert: stamp GOLD 0F11-B275-C4BB-8949
template <typename Stop>
class SourceGuard {
public:
    /// Keeps the action.
    // uses-cert: stamp GOLD BCBC-A08C-DB3A-9307
    explicit SourceGuard(Stop stop) : stop_(std::move(stop)) {}

    /// Runs it.
    // uses-cert: stamp GOLD 43C9-13F8-9A5F-8705
    ~SourceGuard() { stop_(); }

    SourceGuard(const SourceGuard&) = delete;
    SourceGuard& operator=(const SourceGuard&) = delete;

private:
    Stop stop_;
};

}  // namespace atest
