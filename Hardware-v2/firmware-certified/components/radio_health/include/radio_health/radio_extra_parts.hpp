// uses-cert: stamp-file GOLD 6A01-8B8D-467E-9BF5
/// @file
/// The parts "store" and "xtal" of the health group "radio_extra".
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_health {

/// Each part reads the published health on its own, so the store and the
/// crystal of one GET may come from two publications: harmless, because the
/// two are independent of each other.
///
/// The "store" part: the image store and the copy the images come from. It
/// renders the health the radio last published, so a GET reaches neither
/// the bus nor the radio task. Before the store is inspected it has no
/// value, which the group writes as null.
// uses-cert: stamp GOLD 6FF2-A684-8870-2DFF
class StoreHealthSection final : public boot::IHealthSection {
public:
    /// Reads the source it is given, which must outlive the part.
    explicit StoreHealthSection(
        const radio::IRadioHealthSource& radio) noexcept;

    /// Always "store".
    [[nodiscard]] boot::SectionName name() const override;

    /// The store object, nullopt while the store was not inspected.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IRadioHealthSource& radio_;
};

/// The "xtal" part: the crystal values in use, their origin and the state
/// of the two records. It renders the published health. Before the crystal
/// is resolved it has no value, which the group writes as null.
// uses-cert: stamp GOLD 47CE-0A6A-4117-13B2
class XtalHealthSection final : public boot::IHealthSection {
public:
    /// Reads the source it is given, which must outlive the part.
    explicit XtalHealthSection(
        const radio::IRadioHealthSource& radio) noexcept;

    /// Always "xtal".
    [[nodiscard]] boot::SectionName name() const override;

    /// The crystal object, nullopt while the crystal is not known.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IRadioHealthSource& radio_;
};

}  // namespace radio_health
