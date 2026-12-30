#include "alloc_guard.hpp"
#include "engine_fixture.hpp"

#include <doctest/doctest.h>
#include <rk/eq.hpp>

#include <algorithm>
#include <limits>
#include <random>

using namespace rk;
using namespace rktest;

namespace {

EqSettings single(EqType type, float hz, float gain, float q) {
    EqSettings s;
    s.bands[0] = {true, type, hz, gain, q};
    return s;
}

/// Level change of a sine through a settled filter, in dB.
double measure(const EqSettings& s, double hz, double sr) {
    EqControl c;
    c.set(s);
    EqFilter f;
    const int n = static_cast<int>(sr); // 1 s, the second half is measured
    std::vector<float> x(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) x[static_cast<size_t>(i)] = 0.25f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * hz * i / sr));
    double in = 0.0, out = 0.0;
    for (int i = n / 2; i < n; ++i) in += static_cast<double>(x[static_cast<size_t>(i)]) * x[static_cast<size_t>(i)];
    for (int off = 0; off < n; off += 480) f.process(c, sr, &x[static_cast<size_t>(off)], std::min(480, n - off));
    for (int i = n / 2; i < n; ++i) out += static_cast<double>(x[static_cast<size_t>(i)]) * x[static_cast<size_t>(i)];
    return 10.0 * std::log10(out / in);
}

} // namespace

TEST_CASE("eq: the design has the textbook response") {
    const double sr = 48000.0;
    CHECK(eqResponseDb(EqSettings{}, 1000.0, sr) == 0.0);
    CHECK(eqResponseDb(single(EqType::Bell, 1000, 6, 1), 1000, sr) == doctest::Approx(6.0).epsilon(1e-6));
    CHECK(std::fabs(eqResponseDb(single(EqType::Bell, 1000, 6, 1), 30, sr)) < 0.05);
    CHECK(eqResponseDb(single(EqType::LowShelf, 200, -9, 0.71f), 20, sr) == doctest::Approx(-9.0).epsilon(0.01));
    CHECK(eqResponseDb(single(EqType::LowShelf, 200, -9, 0.71f), 200, sr) == doctest::Approx(-4.5).epsilon(0.01));
    CHECK(std::fabs(eqResponseDb(single(EqType::LowShelf, 200, -9, 0.71f), 10000, sr)) < 0.05);
    CHECK(eqResponseDb(single(EqType::HighShelf, 4000, 5, 0.71f), 23000, sr) == doctest::Approx(5.0).epsilon(0.01));
    CHECK(eqResponseDb(single(EqType::HighShelf, 4000, 5, 0.71f), 4000, sr) == doctest::Approx(2.5).epsilon(0.01));
    CHECK(eqResponseDb(single(EqType::HighPass, 100, 0, 0.7071f), 100, sr) == doctest::Approx(-3.01).epsilon(0.01));
    CHECK(eqResponseDb(single(EqType::HighPass, 100, 0, 0.7071f), 25, sr) == doctest::Approx(-24.1).epsilon(0.01)); // 12 dB per octave
    CHECK(eqResponseDb(single(EqType::LowPass, 1000, 0, 0.7071f), 1000, sr) == doctest::Approx(-3.01).epsilon(0.01));
}

TEST_CASE("eq: the filter does what the curve shows") {
    EqSettings all;
    all.bands[0] = {true, EqType::HighPass, 60, 0, 0.71f};
    all.bands[1] = {true, EqType::LowShelf, 150, 4, 0.71f};
    all.bands[2] = {true, EqType::Bell, 400, -7, 3};
    all.bands[3] = {true, EqType::Bell, 1200, 5, 0.5f};
    all.bands[4] = {true, EqType::HighShelf, 5000, -6, 0.9f};
    all.bands[5] = {true, EqType::LowPass, 15000, 0, 1.2f};
    for (double sr : {44100.0, 96000.0})
        for (double hz : {40.0, 150.0, 400.0, 1000.0, 5000.0, 14000.0})
            CHECK(measure(all, hz, sr) == doctest::Approx(eqResponseDb(all, hz, sr)).epsilon(0.01).scale(1.0));
}

TEST_CASE("eq: switched off it passes the signal bit for bit") {
    EqControl c;
    EqFilter f;
    std::mt19937 rng(3);
    std::uniform_real_distribution<float> d(-1.0f, 1.0f);
    std::vector<float> x(4096);
    for (auto& v : x) v = d(rng);
    const auto ref = x;
    f.process(c, 48000.0, x.data(), 4096);
    CHECK(x == ref);
    // On and off again: after the ramp it is the exact input once more.
    c.set(single(EqType::Bell, 500, 12, 1));
    f.process(c, 48000.0, x.data(), 4096);
    CHECK(x != ref);
    c.set(EqSettings{});
    x = ref;
    f.process(c, 48000.0, x.data(), 1024);
    x = ref;
    f.process(c, 48000.0, x.data(), 4096);
    CHECK(x == ref);
}

TEST_CASE("eq: changes while playing do not click") {
    // A low sine has tiny steps from sample to sample, so a click stands out.
    EqControl c;
    EqFilter f;
    const double w = 2.0 * 3.14159265358979 * 100.0 / 48000.0;
    float last = 0.0f, biggest = 0.0f;
    long pos = 0;
    std::mt19937 rng(5);
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    for (int block = 0; block < 600; ++block) {
        if (block % 7 == 3) {
            EqSettings s;
            for (auto& b : s.bands)
                b = {u(rng) > 0.4f, static_cast<EqType>(static_cast<int>(u(rng) * 2.99f)), 20.0f * std::pow(1000.0f, u(rng)), 12.0f * u(rng) - 9.0f, 0.71f};
            c.set(s);
        }
        float x[64];
        for (float& v : x) v = 0.1f * static_cast<float>(std::sin(w * static_cast<double>(pos++)));
        f.process(c, 48000.0, x, 64);
        for (float v : x) {
            biggest = std::max(biggest, std::fabs(v - last));
            last = v;
        }
    }
    // The sine alone moves 0.0013 per sample. Even all bands at once stay far below a click.
    CHECK(biggest < 0.03f);
}

TEST_CASE("eq: broken settings and extreme rates stay finite") {
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    EqSettings bad;
    bad.bands[0] = {true, static_cast<EqType>(99), nan, inf, -inf};
    bad.bands[1] = {true, EqType::LowShelf, inf, -inf, nan};
    bad.bands[2] = {true, EqType::HighShelf, 20000, 18, 0.1f};
    bad.bands[3] = {true, EqType::Bell, 20, 18, 10};
    EqSettings fixed = bad;
    CHECK(sanitize(fixed));
    CHECK_FALSE(sanitize(fixed));
    for (double sr : {8000.0, 48000.0, 768000.0}) {
        EqControl c;
        c.set(bad);
        EqFilter f;
        std::mt19937 rng(9);
        std::uniform_real_distribution<float> d(-1.0f, 1.0f);
        float peak = 0.0f;
        for (int b = 0; b < 200; ++b) {
            float x[256];
            for (float& v : x) v = d(rng);
            f.process(c, sr, x, 256);
            for (float v : x) {
                REQUIRE(std::isfinite(v));
                peak = std::max(peak, std::fabs(v));
            }
        }
        CHECK(peak < 1000.0f);
    }
}

TEST_CASE("eq: fading between two settings") {
    const EqSettings a = single(EqType::Bell, 100, 6, 1), b = single(EqType::Bell, 10000, -6, 1), off;
    CHECK(blendEq(a, b, 0.0f) == a);
    CHECK(blendEq(a, b, 1.0f) == b);
    CHECK(blendEq(a, b, 0.5f).bands[0].freqHz == doctest::Approx(1000.0f));
    CHECK(blendEq(a, b, 0.5f).bands[0].gainDb == doctest::Approx(0.0f));
    CHECK(blendEq(off, a, 0.5f).bands[0].gainDb == doctest::Approx(3.0f));
    CHECK(blendEq(a, off, 0.5f).bands[0].on);
    CHECK(blendEq(a, off, 1.0f) == off);
}

TEST_CASE("engine: speaker EQ, EQ for all speakers and source EQ") {
    auto level = [](auto setup, OutputMode mode, int ch) {
        Rig r(2, 2);
        r.noReverb();
        r.setLayout(presets::stereo(), PannerKind::VBAP, mode);
        for (int i = 0; i < 2; ++i) {
            r.engine.source(i).active = true;
            r.engine.source(i).setPosition(presets::stereo().speakers[static_cast<size_t>(i)].position);
        }
        setup(r.engine);
        long long p0 = 0, p1 = 0;
        r.resize(4800);
        for (int i = 0; i < 6; ++i) {
            fillSine(r.in[0], 1000.0f, 0.1f, 48000.0, p0);
            fillSine(r.in[1], 1000.0f, 0.1f, 48000.0, p1);
            r.run(4800);
        }
        return 20.0 * std::log10(r.rms(ch, 4800));
    };
    const EqSettings cut = single(EqType::Bell, 1000, -12, 1);
    const auto none = [](Engine&) {};
    const auto speaker = [&](Engine& e) { e.setSpeakerEq(1, cut); };
    const auto all = [&](Engine& e) { e.setMasterEq(cut); };
    const auto both = [&](Engine& e) { e.setMasterEq(cut); e.setSpeakerEq(1, cut); };
    const auto source = [&](Engine& e) { e.source(0).eq.set(cut); };
    const auto Spk = OutputMode::Speakers, Hp = OutputMode::Headphones;
    const double ref = level(none, Spk, 0);
    CHECK(level(speaker, Spk, 0) == doctest::Approx(ref).epsilon(1e-4));
    CHECK(level(speaker, Spk, 1) == doctest::Approx(ref - 12.0).epsilon(0.002));
    CHECK(level(all, Spk, 0) == doctest::Approx(ref - 12.0).epsilon(0.002));
    CHECK(level(both, Spk, 1) == doctest::Approx(ref - 24.0).epsilon(0.002));
    CHECK(level(source, Spk, 0) == doctest::Approx(ref - 12.0).epsilon(0.002));
    CHECK(level(source, Spk, 1) == doctest::Approx(ref).epsilon(1e-4));
    // The speaker EQ corrects real speakers, headphones do not need it.
    CHECK(level(both, Hp, 1) == doctest::Approx(level(none, Hp, 1)).epsilon(1e-6));
}

TEST_CASE("engine: source EQ also shapes the reverb send") {
    auto reverbIn = [](bool cut) {
        Rig r(1, 2);
        r.setLayout(presets::stereo(), PannerKind::VBAP);
        r.engine.source(0).active = true;
        if (cut) r.engine.source(0).eq.set(single(EqType::HighPass, 1000, 0, 0.71f));
        long long p = 0;
        r.resize(4800);
        for (int i = 0; i < 4; ++i) {
            fillSine(r.in[0], 100.0f, 0.1f, 48000.0, p);
            r.engine.takeReverbInput();
            r.run(4800);
        }
        return r.engine.takeReverbInput();
    };
    CHECK(reverbIn(true) < 0.02f * reverbIn(false));
}

TEST_CASE("engine: EQ never allocates, all speakers and sources at once") {
    Rig r(64, 128, 256);
    r.setLayout(presets::ring(64, 3.0f), PannerKind::DBAP);
    for (int s = 0; s < 64; ++s) r.engine.source(s).active = true;
    for (auto& c : r.in) std::fill(c.begin(), c.end(), 0.01f);
    r.settle();
    std::mt19937 rng(1);
    std::uniform_real_distribution<float> u(-12.0f, 12.0f);
    for (int k = 0; k < 20; ++k) {
        const EqSettings s = single(EqType::Bell, 500, u(rng), 1);
        r.engine.setMasterEq(s);
        for (int m = 0; m < 64; ++m) r.engine.setSpeakerEq(m, s);
        for (int m = 0; m < 64; ++m) r.engine.source(m).eq.set(s);
        rktest::AllocGuard guard;
        r.run(256);
        CHECK(guard.allocations() == 0);
    }
    for (const auto& c : r.out)
        for (int i = 0; i < 256; ++i) REQUIRE(std::isfinite(c[static_cast<size_t>(i)]));
}
