// uses-cert: stamp-file GOLD BA96-A9E3-D1AA-B86F
/// @file
/// Dimension tags, unit tags and the concepts that bind them.
#pragma once

#include <concepts>
#include <cstdint>
#include <ratio>

namespace core {

namespace dim {

/// Duration.
// uses-cert: stamp GOLD 167D-DDC0-55F5-09CA
struct Time {};
/// Cycles per second.
// uses-cert: stamp GOLD 32C9-CB2F-24C0-64F2
struct Frequency {};
/// Relative level: a ratio between two powers.
// uses-cert: stamp GOLD 005B-60B2-2F5C-06DB
struct Gain {};
/// Absolute power level.
// uses-cert: stamp GOLD DC13-BD00-A366-AA18
struct PowerLevel {};
/// Absolute level of a signal at an antenna, referred to a voltage.
// uses-cert: stamp GOLD 362C-AED0-869F-8D84
struct VoltageLevel {};
/// Level of a digital audio signal, referred to its full scale.
// uses-cert: stamp GOLD 1AC2-DD51-8E7F-46BF
struct DigitalLevel {};
/// Temperature on the Celsius scale.
// uses-cert: stamp GOLD F60B-551F-6DC9-3F74
struct Temperature {};
/// Electric current.
// uses-cert: stamp GOLD 39FE-674C-10EC-877A
struct Current {};
/// Electric potential.
// uses-cert: stamp GOLD 9363-F78C-ACEA-12E1
struct Voltage {};
/// Relative error of a frequency.
// uses-cert: stamp GOLD 8838-4B0C-BE42-8137
struct Deviation {};
/// Share of a whole.
// uses-cert: stamp GOLD 824D-A449-647A-A65F
struct Fraction {};
/// Rate at which energy is used; an absolute power level is PowerLevel.
// uses-cert: stamp GOLD 92CA-DF04-5296-64A6
struct Power {};
/// Electric charge.
// uses-cert: stamp GOLD 13CF-25D8-6233-3EF4
struct Charge {};
/// Energy.
// uses-cert: stamp GOLD 0839-293C-A189-210E
struct Energy {};
/// Amount of memory.
// uses-cert: stamp GOLD A7E8-BAFC-27B5-2BF5
struct Storage {};
/// Symbols per second on a serial line.
// uses-cert: stamp GOLD 1A80-7F9E-E9C0-3062
struct SymbolRate {};

}  // namespace dim

/// Milliseconds.
// uses-cert: stamp GOLD BD90-7298-3E84-ADCB
struct ms {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Seconds.
// uses-cert: stamp GOLD 5097-9EFC-FC95-7E33
struct s {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Microseconds.
// uses-cert: stamp GOLD DD30-9A66-B158-3A72
struct us {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::micro;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Hertz.
// uses-cert: stamp GOLD 97A8-EA39-F6F2-7D3F
struct Hz {
    /// What the unit measures.
    using Dimension = dim::Frequency;
    /// Size of one unit, relative to the hertz.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Kilohertz.
// uses-cert: stamp GOLD B178-A6C9-CDA7-0892
struct kHz {
    /// What the unit measures.
    using Dimension = dim::Frequency;
    /// Size of one unit, relative to the hertz.
    using Scale = std::kilo;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels.
// uses-cert: stamp GOLD 06BD-CB21-92AD-9BCB
struct dB {
    /// What the unit measures.
    using Dimension = dim::Gain;
    /// Size of one unit, relative to the decibel.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a decibel.
// uses-cert: stamp GOLD 075D-D061-A950-37EA
struct ddB {
    /// What the unit measures.
    using Dimension = dim::Gain;
    /// Size of one unit, relative to the decibel.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to one milliwatt.
// uses-cert: stamp GOLD 56EF-C9A0-8E55-53E3
struct dBm {
    /// What the unit measures.
    using Dimension = dim::PowerLevel;
    /// Size of one unit, relative to the dBm.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to one microvolt: the signal strength of the tuner.
// uses-cert: stamp GOLD 1033-CA65-5842-CB02
struct dBuV {
    /// What the unit measures.
    using Dimension = dim::VoltageLevel;
    /// Size of one unit, relative to the dBuV.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to the full scale of a digital audio signal.
// uses-cert: stamp GOLD 6512-6B72-7A6A-CF31
struct dBFS {
    /// What the unit measures.
    using Dimension = dim::DigitalLevel;
    /// Size of one unit, relative to the dBFS.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a decibel referred to the full scale of a digital signal.
// uses-cert: stamp GOLD 3C94-DDF0-B0AC-F3A9
struct ddBFS {
    /// What the unit measures.
    using Dimension = dim::DigitalLevel;
    /// Size of one unit, relative to the dBFS.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Degrees Celsius.
// uses-cert: stamp GOLD AA99-8971-453B-23F1
struct degC {
    /// What the unit measures.
    using Dimension = dim::Temperature;
    /// Size of one unit, relative to the degree Celsius.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a degree Celsius.
// uses-cert: stamp GOLD BB58-CAE2-72A3-CCDA
struct ddegC {
    /// What the unit measures.
    using Dimension = dim::Temperature;
    /// Size of one unit, relative to the degree Celsius.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Milliamperes.
// uses-cert: stamp GOLD 48E6-9A39-3315-6D59
struct mA {
    /// What the unit measures.
    using Dimension = dim::Current;
    /// Size of one unit, relative to the ampere.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Millivolts.
// uses-cert: stamp GOLD DD89-A403-346E-4FA9
struct mV {
    /// What the unit measures.
    using Dimension = dim::Voltage;
    /// Size of one unit, relative to the volt.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Parts per million.
// uses-cert: stamp GOLD 0E8C-D0EB-8312-6453
struct ppm {
    /// What the unit measures.
    using Dimension = dim::Deviation;
    /// Size of one unit, relative to the whole.
    using Scale = std::micro;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Hundredths of a whole.
// uses-cert: stamp GOLD 121A-C27B-B3E3-89B2
struct percent {
    /// What the unit measures.
    using Dimension = dim::Fraction;
    /// Size of one unit, relative to the whole.
    using Scale = std::centi;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Bytes.
// uses-cert: stamp GOLD F399-0E67-CB2E-3B95
struct bytes {
    /// What the unit measures.
    using Dimension = dim::Storage;
    /// Size of one unit, relative to the byte.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Symbols per second.
// uses-cert: stamp GOLD 732A-F972-B098-4997
struct baud {
    /// What the unit measures.
    using Dimension = dim::SymbolRate;
    /// Size of one unit, relative to the baud.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Milliwatts.
// uses-cert: stamp GOLD 5103-F2B5-4E08-5FFD
struct mW {
    /// What the unit measures.
    using Dimension = dim::Power;
    /// Size of one unit, relative to the watt.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Milliampere hours.
// uses-cert: stamp GOLD 120A-7D46-E6C7-9E12
struct mAh {
    /// What the unit measures.
    using Dimension = dim::Charge;
    /// Size of one unit, relative to the ampere hour.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Milliwatt hours.
// uses-cert: stamp GOLD DB47-427D-003E-491C
struct mWh {
    /// What the unit measures.
    using Dimension = dim::Energy;
    /// Size of one unit, relative to the watt hour.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// A unit tag: it names a dimension, a scale and a representation.
template <typename U>
concept Unit = requires {
    typename U::Dimension;
    typename U::Scale;
    typename U::Rep;
} && std::signed_integral<typename U::Rep>;

/// A unit that measures the given dimension.
template <typename U, typename Dim>
concept UnitOf = Unit<U> && std::same_as<typename U::Dimension, Dim>;

}  // namespace core
