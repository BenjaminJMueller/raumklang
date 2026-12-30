#include "rk/eq.hpp"

#include "rk/math.hpp"

#include <algorithm>
#include <cmath>
#include <complex>

namespace rk {

namespace {
constexpr double kPiD = 3.14159265358979323846;
}

EqBand defaultEqBand(int index) noexcept {
    static const EqBand list[kEqBands] = {
        {false, EqType::HighPass, 40.0f, 0.0f, 0.71f},   {false, EqType::LowShelf, 120.0f, 0.0f, 0.71f},
        {false, EqType::Bell, 300.0f, 0.0f, 1.0f},       {false, EqType::Bell, 1000.0f, 0.0f, 1.0f},
        {false, EqType::Bell, 3000.0f, 0.0f, 1.0f},      {false, EqType::HighShelf, 8000.0f, 0.0f, 0.71f},
    };
    return list[std::clamp(index, 0, kEqBands - 1)];
}

EqSettings::EqSettings() noexcept {
    for (int i = 0; i < kEqBands; ++i) bands[static_cast<size_t>(i)] = defaultEqBand(i);
}

int EqSettings::numActive() const noexcept {
    int n = 0;
    for (const auto& b : bands) n += b.on ? 1 : 0;
    return n;
}

bool eqHasGain(EqType t) noexcept { return t == EqType::Bell || t == EqType::LowShelf || t == EqType::HighShelf; }

bool sanitize(EqSettings& s) noexcept {
    const EqSettings before = s;
    for (int i = 0; i < kEqBands; ++i) {
        EqBand& b = s.bands[static_cast<size_t>(i)];
        const EqBand def = defaultEqBand(i);
        if (static_cast<int>(b.type) < 0 || b.type >= EqType::count) b.type = def.type;
        b.freqHz = safeClamp(b.freqHz, kEqMinHz, kEqMaxHz, def.freqHz);
        b.gainDb = safeClamp(b.gainDb, -kEqMaxGainDb, kEqMaxGainDb, 0.0f);
        b.q = safeClamp(b.q, kEqMinQ, kEqMaxQ, def.q);
    }
    return s != before; // NaN never equals itself, so it counts as changed
}

EqFilter::Coefs EqFilter::design(const EqBand& b, double sampleRate) noexcept {
    Coefs c;
    // Below Nyquist also at low sample rates.
    const double f = std::min(static_cast<double>(b.freqHz), 0.45 * sampleRate);
    const double a = std::pow(10.0, b.gainDb / 40.0);
    const double g = std::tan(kPiD * f / sampleRate);
    const double q = b.q;
    c.g = g;
    c.k = 1.0 / q;
    if (!b.on) return c; // m = 1, 0, 0: passes through
    switch (b.type) {
        case EqType::Bell:
            c.k = 1.0 / (q * a);
            c.m1 = c.k * (a * a - 1.0);
            break;
        case EqType::LowShelf:
            c.g = g / std::sqrt(a);
            c.m1 = c.k * (a - 1.0);
            c.m2 = a * a - 1.0;
            break;
        case EqType::HighShelf:
            c.g = g * std::sqrt(a);
            c.m0 = a * a;
            c.m1 = c.k * (1.0 - a) * a;
            c.m2 = 1.0 - a * a;
            break;
        case EqType::HighPass:
            c.m1 = -c.k;
            c.m2 = -1.0;
            break;
        case EqType::LowPass:
            c.m0 = 0.0;
            c.m2 = 1.0;
            break;
        case EqType::count: break;
    }
    return c;
}

double eqBandResponseDb(const EqBand& b, double hz, double sampleRate) noexcept {
    if (!b.on) return 0.0;
    const auto c = EqFilter::design(b, sampleRate);
    // Bilinear transform: s = j tan(w/2) / g.
    const std::complex<double> s(0.0, std::tan(kPiD * std::min(hz, 0.4999 * sampleRate) / sampleRate) / c.g);
    const std::complex<double> h = c.m0 + (c.m1 * s + c.m2) / (s * s + c.k * s + 1.0);
    return 20.0 * std::log10(std::max(1.0e-9, std::abs(h)));
}

double eqResponseDb(const EqSettings& s, double hz, double sampleRate) noexcept {
    double sum = 0.0;
    for (const auto& b : s.bands) sum += eqBandResponseDb(b, hz, sampleRate);
    return sum;
}

EqSettings blendEq(const EqSettings& a, const EqSettings& b, float t) noexcept {
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    EqSettings r = b;
    for (size_t i = 0; i < r.bands.size(); ++i) {
        const EqBand& x = a.bands[i];
        const EqBand& y = b.bands[i];
        EqBand& o = r.bands[i];
        if (!x.on && !y.on) continue;
        if (x.on && y.on && x.type == y.type) {
            o.freqHz = std::exp(std::log(x.freqHz) + (std::log(y.freqHz) - std::log(x.freqHz)) * t);
            o.gainDb = x.gainDb + (y.gainDb - x.gainDb) * t;
            o.q = x.q + (y.q - x.q) * t;
        } else if (!x.on && eqHasGain(y.type)) {
            o.gainDb = y.gainDb * t; // fades in where it ends up
        } else if (!y.on && eqHasGain(x.type)) {
            o = x;
            o.gainDb = x.gainDb * (1.0f - t);
        }
    }
    return r;
}

// ---------------------------------------------------------------------------------------

EqControl::EqControl() noexcept {
    const EqSettings def;
    for (size_t i = 0; i < bands_.size(); ++i) {
        bands_[i].type.store(static_cast<int>(def.bands[i].type));
        bands_[i].freqHz.store(def.bands[i].freqHz);
        bands_[i].q.store(def.bands[i].q);
    }
}

void EqControl::set(const EqSettings& raw) noexcept {
    EqSettings s = raw;
    sanitize(s);
    if (s == get()) return;
    for (size_t i = 0; i < bands_.size(); ++i) {
        const EqBand& b = s.bands[i];
        bands_[i].on.store(b.on, std::memory_order_relaxed);
        bands_[i].type.store(static_cast<int>(b.type), std::memory_order_relaxed);
        bands_[i].freqHz.store(b.freqHz, std::memory_order_relaxed);
        bands_[i].gainDb.store(b.gainDb, std::memory_order_relaxed);
        bands_[i].q.store(b.q, std::memory_order_relaxed);
    }
    // A block that read half of this sees the new version next time and reads again.
    version_.fetch_add(1, std::memory_order_release);
}

EqSettings EqControl::get() const noexcept {
    EqSettings s;
    for (size_t i = 0; i < bands_.size(); ++i) {
        s.bands[i].on = bands_[i].on.load(std::memory_order_relaxed);
        s.bands[i].type = static_cast<EqType>(bands_[i].type.load(std::memory_order_relaxed));
        s.bands[i].freqHz = bands_[i].freqHz.load(std::memory_order_relaxed);
        s.bands[i].gainDb = bands_[i].gainDb.load(std::memory_order_relaxed);
        s.bands[i].q = bands_[i].q.load(std::memory_order_relaxed);
    }
    return s;
}

// ---------------------------------------------------------------------------------------

void EqFilter::reset() noexcept {
    if (fresh_) return;
    *this = EqFilter{};
}

void EqFilter::process(const EqControl& control, double sampleRate, float* buf, int n) noexcept {
    const uint32_t v = control.version();
    if (v != seen_) {
        seen_ = v;
        const EqSettings s = control.get();
        const int ramp = std::max(1, static_cast<int>(0.01 * sampleRate));
        for (size_t i = 0; i < bands_.size(); ++i) {
            Band& b = bands_[i];
            const bool on = s.bands[i].on;
            if (!on && b.idle) continue;
            Coefs t = design(s.bands[i], sampleRate);
            if (!on) { t.g = b.cur.g; t.k = b.cur.k; } // fade out where it is
            b.target = t;
            if (fresh_) {
                b.cur = t;
                b.rampLeft = 0;
                b.idle = false;
                continue;
            }
            if (b.idle) { // fade in where it will be
                b.cur = Coefs{};
                b.cur.g = t.g;
                b.cur.k = t.k;
                b.ic1 = b.ic2 = 0.0;
                b.idle = false;
            }
            const double r = 1.0 / ramp;
            b.step = {(t.g - b.cur.g) * r, (t.k - b.cur.k) * r, (t.m0 - b.cur.m0) * r, (t.m1 - b.cur.m1) * r, (t.m2 - b.cur.m2) * r};
            b.rampLeft = ramp;
        }
        anyActive_ = std::any_of(bands_.begin(), bands_.end(), [](const Band& b) { return !b.idle; });
    }
    fresh_ = false;
    if (!anyActive_) return;

    bool any = false;
    for (Band& b : bands_) {
        if (b.idle) continue;
        double s1 = b.ic1, s2 = b.ic2;
        int i = 0;
        const int ramped = std::min(n, b.rampLeft);
        for (; i < ramped; ++i) {
            Coefs& c = b.cur;
            c.g += b.step.g;
            c.k += b.step.k;
            c.m0 += b.step.m0;
            c.m1 += b.step.m1;
            c.m2 += b.step.m2;
            const double a1 = 1.0 / (1.0 + c.g * (c.g + c.k)), a2 = c.g * a1, a3 = c.g * a2;
            const double v0 = buf[i], v3 = v0 - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
            s1 = 2.0 * v1 - s1;
            s2 = 2.0 * v2 - s2;
            buf[i] = static_cast<float>(c.m0 * v0 + c.m1 * v1 + c.m2 * v2);
        }
        if (b.rampLeft > 0) {
            b.rampLeft -= ramped;
            if (b.rampLeft == 0) b.cur = b.target; // exact, no rounding left over
        }
        if (i < n) {
            const Coefs c = b.cur;
            const double a1 = 1.0 / (1.0 + c.g * (c.g + c.k)), a2 = c.g * a1, a3 = c.g * a2;
            for (; i < n; ++i) {
                const double v0 = buf[i], v3 = v0 - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
                s1 = 2.0 * v1 - s1;
                s2 = 2.0 * v2 - s2;
                buf[i] = static_cast<float>(c.m0 * v0 + c.m1 * v1 + c.m2 * v2);
            }
        }
        b.ic1 = std::isfinite(s1) && std::fabs(s1) > 1.0e-20 ? s1 : 0.0;
        b.ic2 = std::isfinite(s2) && std::fabs(s2) > 1.0e-20 ? s2 : 0.0;
        if (b.rampLeft == 0 && b.cur.m0 == 1.0 && b.cur.m1 == 0.0 && b.cur.m2 == 0.0) b.idle = true;
        any = any || !b.idle;
    }
    anyActive_ = any;
}

} // namespace rk
