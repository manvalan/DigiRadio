# uses-cert: stamp-file GOLD 4805-0D89-CB03-2B65
"""The two filters of the equalizer of program v5, by the RBJ formulas, and
the way back from their coefficients to centre, Q and gain.

A filter is the list B0 B1 B2 A1 A2, the A with the sign of the export: the
feedback terms are added."""

import math

import eq_default_constants as const


# uses-cert: stamp GOLD 22EB-3FFF-EC2F-5D89
def signed(word):
    """Reads an unsigned 32-bit word as two's complement."""
    if word >= 1 << (const.WORD_BITS - 1):
        return word - (1 << const.WORD_BITS)
    return word


# uses-cert: stamp GOLD F5F0-5002-6FAC-6093
def word_of(value):
    """Returns the signed 8.24 word nearest to the value."""
    return round(value * (1 << const.FRACTION_BITS))


# uses-cert: stamp GOLD E938-139F-08B6-8D2D
def _angle(centre_hz):
    """Angular frequency of a centre, in radians per sample."""
    return 2 * math.pi * centre_hz / const.SAMPLE_RATE_HZ


# uses-cert: stamp GOLD F441-9193-09CA-9EC9
def _centre(omega):
    """Centre in Hz of an angular frequency."""
    return omega * const.SAMPLE_RATE_HZ / (2 * math.pi)


# uses-cert: stamp GOLD 74C5-11B8-0113-ECA5
def high_pass(centre_hz, quality):
    """Returns the second order high pass."""
    omega = _angle(centre_hz)
    alpha = math.sin(omega) / (2 * quality)
    cosine, norm = math.cos(omega), 1 + alpha
    edge = (1 + cosine) / 2 / norm
    return [edge, -(1 + cosine) / norm, edge,
            2 * cosine / norm, -(1 - alpha) / norm]


# uses-cert: stamp GOLD CEBE-1FB4-55B1-E0D4
def _terms(centre_hz, quality, gain_db):
    """Returns (omega, alpha times amplitude, alpha over amplitude)."""
    omega = _angle(centre_hz)
    alpha = math.sin(omega) / (2 * quality)
    amplitude = const.DB_BASE ** (gain_db / const.PEAK_DB_PER_DECADE)
    return omega, alpha * amplitude, alpha / amplitude


# uses-cert: stamp GOLD 8B65-2FAB-A713-834B
def peaking(centre_hz, quality, gain_db):
    """Returns the peaking filter."""
    omega, up, down = _terms(centre_hz, quality, gain_db)
    middle = 2 * math.cos(omega) / (1 + down)
    return [(1 + up) / (1 + down), -middle, (1 - up) / (1 + down),
            middle, -(1 - down) / (1 + down)]


# uses-cert: stamp GOLD 55C1-D4DB-BE7D-4D21
def _poles(biquad):
    """Returns (alpha over amplitude, omega) from the feedback terms."""
    feedback_one, feedback_two = biquad[-2], biquad[-1]
    down = (1 + feedback_two) / (1 - feedback_two)
    return down, math.acos(feedback_one * (1 + down) / 2)


# uses-cert: stamp GOLD 4D7C-0EC8-0148-A2CD
def high_pass_of(biquad):
    """Returns (centre, Q) of a high pass."""
    alpha, omega = _poles(biquad)
    return _centre(omega), math.sin(omega) / (2 * alpha)


# uses-cert: stamp GOLD D7F8-180C-996C-FEA1
def peaking_of(biquad):
    """Returns (centre, Q, gain in dB) of a peaking filter."""
    down, omega = _poles(biquad)
    up = (biquad[0] - biquad[2]) * (1 + down) / 2
    quality = math.sin(omega) / (2 * math.sqrt(up * down))
    amplitude = math.sqrt(up / down)
    gain = const.PEAK_DB_PER_DECADE * math.log(amplitude, const.DB_BASE)
    return _centre(omega), quality, gain
