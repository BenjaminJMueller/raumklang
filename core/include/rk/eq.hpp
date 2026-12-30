// Raumklang core: parametric equaliser for loudspeakers and sources.
//
// EqSettings is plain data (UI, project file). EqControl hands it to the audio thread without
// locks. EqFilter runs on the audio thread: state variable filters (trapezoidal integration,
// after Andrew Simper, Cytomic), whose coefficients can move while audio runs, so dragging a
// band or switching it on and off never clicks. A band that does nothing costs nothing.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace rk {

enum class EqType : int { Bell = 0, LowShelf = 1, HighShelf = 2, HighPass = 3, LowPass = 4, count };

inline constexpr int kEqBands = 6;
inline constexpr float kEqMinHz = 20.0f, kEqMaxHz = 20000.0f;
inline constexpr float kEqMaxGainDb = 18.0f;
inline constexpr float kEqMinQ = 0.1f, kEqMaxQ = 10.0f;

struct EqBand {
    bool on = false;
    EqType type = EqType::Bell;
    float freqHz = 1000.0f;
    float gainDb = 0.0f; // bell and shelves only
    float q = 0.71f;
    bool operator==(const EqBand& o) const noexcept {
        return on == o.on && type == o.type && freqHz == o.freqHz && gainDb == o.gainDb && q == o.q;
    }
    bool operator!=(const EqBand& o) const noexcept { return !(*this == o); }
};

/// A band as it is before anyone touched it: high-pass, low shelf, three bells, high shelf.
EqBand defaultEqBand(int index) noexcept;

struct EqSettings {
    std::array<EqBand, kEqBands> bands;
    EqSettings() noexcept;
    bool operator==(const EqSettings& o) const noexcept { return bands == o.bands; }
    bool operator!=(const EqSettings& o) const noexcept { return !(*this == o); }
    /// Number of bands that are switched on.
    int numActive() const noexcept;
};

bool eqHasGain(EqType t) noexcept;
/// Clamps every value into range and replaces NaN and infinity. True if anything changed.
bool sanitize(EqSettings& s) noexcept;
/// Response in dB at `hz` for a filter running at `sampleRate`.
double eqBandResponseDb(const EqBand& b, double hz, double sampleRate) noexcept;
double eqResponseDb(const EqSettings& s, double hz, double sampleRate) noexcept;
/// Between two settings, t = 0..1: gains and frequencies glide, a filter type switches.
EqSettings blendEq(const EqSettings& a, const EqSettings& b, float t) noexcept;

/// The settings of one equaliser, written by one non-audio thread, read by the audio thread.
class EqControl {
public:
    EqControl() noexcept;
    /// Does nothing when the settings are the same as before.
    void set(const EqSettings& s) noexcept;
    uint32_t version() const noexcept { return version_.load(std::memory_order_acquire); }
    EqSettings get() const noexcept;

private:
    struct Band {
        std::atomic<bool> on{false};
        std::atomic<int> type{0};
        std::atomic<float> freqHz{1000.0f}, gainDb{0.0f}, q{0.71f};
    };
    std::array<Band, kEqBands> bands_;
    std::atomic<uint32_t> version_{0};
};

class EqFilter {
public:
    /// Clears the filter and takes the next settings over without a ramp.
    void reset() noexcept;
    /// In place. Never allocates or blocks. Changes glide over 10 ms.
    void process(const EqControl& control, double sampleRate, float* buf, int n) noexcept;

private:
    struct Coefs { double g = 0.1, k = 1.4, m0 = 1.0, m1 = 0.0, m2 = 0.0; };
    struct Band {
        Coefs cur, target, step;
        int rampLeft = 0;
        bool idle = true; // passes the signal through unchanged
        double ic1 = 0.0, ic2 = 0.0;
    };
    static Coefs design(const EqBand& b, double sampleRate) noexcept;
    friend double eqBandResponseDb(const EqBand&, double, double) noexcept;

    std::array<Band, kEqBands> bands_;
    uint32_t seen_ = 0; // version 0 is the default: all bands off
    bool fresh_ = true;
    bool anyActive_ = false;
};

} // namespace rk
