// uses-cert: stamp-file GOLD 3C53-4A77-8900-1E7C
/// @file
/// Dimension tags, unit tags and the concepts that bind them.
#pragma once

#include <concepts>
#include <cstdint>
#include <ratio>

namespace core {

namespace dim {

/// Duration.
// uses-cert: stamp GOLD 0181-B2D3-B33D-7B81
struct Time {};
/// Cycles per second.
// uses-cert: stamp GOLD D37D-55E4-4E1F-0A53
struct Frequency {};
/// Relative level: a ratio between two powers.
// uses-cert: stamp GOLD AB1C-EC68-5751-0E71
struct Gain {};
/// Absolute power level.
// uses-cert: stamp GOLD C398-AE78-AA8C-A88F
struct PowerLevel {};
/// Absolute level of a signal at an antenna, referred to a voltage.
// uses-cert: stamp GOLD AC68-78B7-A61B-1C88
struct VoltageLevel {};
/// Level of a digital audio signal, referred to its full scale.
// uses-cert: stamp GOLD 9632-3072-261C-E497
struct DigitalLevel {};
/// Temperature on the Celsius scale.
// uses-cert: stamp GOLD 34FB-5C43-623F-26A1
struct Temperature {};
/// Electric current.
// uses-cert: stamp GOLD 4642-24E4-39A4-7409
struct Current {};
/// Electric potential.
// uses-cert: stamp GOLD 1D32-7A1C-733E-63D4
struct Voltage {};
/// Relative error of a frequency.
// uses-cert: stamp GOLD 690E-4E3F-8BF7-1F37
struct Deviation {};
/// Share of a whole.
// uses-cert: stamp GOLD 4655-2383-5823-3576
struct Fraction {};
/// Amount of memory.
// uses-cert: stamp GOLD 80EC-B63A-EBAD-DF45
struct Storage {};
/// Symbols per second on a serial line.
// uses-cert: stamp GOLD BF22-ED5C-349E-5993
struct SymbolRate {};

}  // namespace dim

/// Milliseconds.
// uses-cert: stamp GOLD EBA3-4329-A88B-97C3
struct ms {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Seconds.
// uses-cert: stamp GOLD 521D-9775-4733-EBE3
struct s {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Microseconds.
// uses-cert: stamp GOLD F70F-A512-E80E-94D7
struct us {
    /// What the unit measures.
    using Dimension = dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::micro;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Hertz.
// uses-cert: stamp GOLD 5083-A6BE-CDD7-4BAF
struct Hz {
    /// What the unit measures.
    using Dimension = dim::Frequency;
    /// Size of one unit, relative to the hertz.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Kilohertz.
// uses-cert: stamp GOLD B019-B118-054B-130D
struct kHz {
    /// What the unit measures.
    using Dimension = dim::Frequency;
    /// Size of one unit, relative to the hertz.
    using Scale = std::kilo;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels.
// uses-cert: stamp GOLD 0FB7-2626-9AAB-4876
struct dB {
    /// What the unit measures.
    using Dimension = dim::Gain;
    /// Size of one unit, relative to the decibel.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a decibel.
// uses-cert: stamp GOLD F6DE-BB66-2D0A-5D3B
struct ddB {
    /// What the unit measures.
    using Dimension = dim::Gain;
    /// Size of one unit, relative to the decibel.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to one milliwatt.
// uses-cert: stamp GOLD 4080-0156-9289-0BF3
struct dBm {
    /// What the unit measures.
    using Dimension = dim::PowerLevel;
    /// Size of one unit, relative to the dBm.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to one microvolt: the signal strength of the tuner.
// uses-cert: stamp GOLD 8D40-3B85-E29F-5195
struct dBuV {
    /// What the unit measures.
    using Dimension = dim::VoltageLevel;
    /// Size of one unit, relative to the dBuV.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Decibels referred to the full scale of a digital audio signal.
// uses-cert: stamp GOLD 745B-4DE3-E53B-2694
struct dBFS {
    /// What the unit measures.
    using Dimension = dim::DigitalLevel;
    /// Size of one unit, relative to the dBFS.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a decibel referred to the full scale of a digital signal.
// uses-cert: stamp GOLD 8483-6490-CB53-B13E
struct ddBFS {
    /// What the unit measures.
    using Dimension = dim::DigitalLevel;
    /// Size of one unit, relative to the dBFS.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Degrees Celsius.
// uses-cert: stamp GOLD D440-C18E-17A6-A0FC
struct degC {
    /// What the unit measures.
    using Dimension = dim::Temperature;
    /// Size of one unit, relative to the degree Celsius.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Tenths of a degree Celsius.
// uses-cert: stamp GOLD 6ECE-53C3-B0AD-4FCA
struct ddegC {
    /// What the unit measures.
    using Dimension = dim::Temperature;
    /// Size of one unit, relative to the degree Celsius.
    using Scale = std::deci;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Milliamperes.
// uses-cert: stamp GOLD DDEA-2D24-76B0-CD9F
struct mA {
    /// What the unit measures.
    using Dimension = dim::Current;
    /// Size of one unit, relative to the ampere.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Millivolts.
// uses-cert: stamp GOLD 0DA5-DA82-9A7A-4648
struct mV {
    /// What the unit measures.
    using Dimension = dim::Voltage;
    /// Size of one unit, relative to the volt.
    using Scale = std::milli;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Parts per million.
// uses-cert: stamp GOLD 6CA9-467C-8A2A-10C5
struct ppm {
    /// What the unit measures.
    using Dimension = dim::Deviation;
    /// Size of one unit, relative to the whole.
    using Scale = std::micro;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Hundredths of a whole.
// uses-cert: stamp GOLD 680B-F03F-F595-9150
struct percent {
    /// What the unit measures.
    using Dimension = dim::Fraction;
    /// Size of one unit, relative to the whole.
    using Scale = std::centi;
    /// Integer that holds the count.
    using Rep = std::int32_t;
};

/// Bytes.
// uses-cert: stamp GOLD C0D1-75DA-B07E-1B33
struct bytes {
    /// What the unit measures.
    using Dimension = dim::Storage;
    /// Size of one unit, relative to the byte.
    using Scale = std::ratio<1>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

/// Symbols per second.
// uses-cert: stamp GOLD 1EBE-4216-E988-5368
struct baud {
    /// What the unit measures.
    using Dimension = dim::SymbolRate;
    /// Size of one unit, relative to the baud.
    using Scale = std::ratio<1>;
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
