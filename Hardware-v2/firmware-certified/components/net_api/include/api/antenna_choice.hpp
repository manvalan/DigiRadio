// uses-cert: stamp-file GOLD D0C7-C9F6-143D-D401
/// @file
/// Where the antenna capacitor of a tune comes from.
#pragma once

#include <cstdint>
#include <optional>

namespace api {

/// The sources of the antenna capacitor of a tune.
enum class AntennaSource : std::uint8_t {
    /// The chip chooses it, as in seek and scan.
    Automatic,
    /// The one calibrate-antenna saved for the band; automatic without it.
    Saved,
    /// The step the request gives.
    Fixed,
};

/// The antenna capacitor a tune asks for. Only a fixed choice carries a
/// step, so that a step never comes with another source.
// uses-cert: stamp GOLD 55A9-DF75-C231-C44E
class AntennaChoice {
public:
    /// The chip chooses.
    // uses-cert: stamp GOLD 71B7-4C60-8C13-A8B9
    [[nodiscard]] static constexpr AntennaChoice automatic() noexcept
    {
        return AntennaChoice{AntennaSource::Automatic, std::nullopt};
    }

    /// The capacitor saved for the band.
    // uses-cert: stamp GOLD 34F0-A5B3-2609-CF95
    [[nodiscard]] static constexpr AntennaChoice saved() noexcept
    {
        return AntennaChoice{AntennaSource::Saved, std::nullopt};
    }

    /// This step, as the request gives it.
    // uses-cert: stamp GOLD 95C0-AE39-B826-33A3
    [[nodiscard]] static constexpr AntennaChoice fixed(
        std::uint8_t step) noexcept
    {
        return AntennaChoice{AntennaSource::Fixed, step};
    }

    /// Where the capacitor comes from.
    // uses-cert: stamp GOLD 5CB2-DD58-C902-D42F
    [[nodiscard]] constexpr AntennaSource source() const noexcept
    {
        return source_;
    }

    /// The step of a fixed choice; none for the others.
    // uses-cert: stamp GOLD 6EE1-8498-6A00-97FA
    [[nodiscard]] constexpr std::optional<std::uint8_t> step() const noexcept
    {
        return step_;
    }

    /// Same source and same step.
    [[nodiscard]] constexpr bool operator==(
        const AntennaChoice&) const noexcept = default;

private:
    // uses-cert: stamp GOLD 25F4-7404-873E-BB62
    constexpr AntennaChoice(AntennaSource source,
                            std::optional<std::uint8_t> step) noexcept
        : source_(source), step_(step)
    {
    }

    AntennaSource source_;
    std::optional<std::uint8_t> step_;
};

}  // namespace api
