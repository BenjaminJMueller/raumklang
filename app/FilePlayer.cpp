#include "FilePlayer.h"

#include <rk_ui/Strings.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

namespace rkapp {
namespace {

juce::AudioFormatManager& formats() {
    static juce::AudioFormatManager m;
    static const bool once = [] { m.registerBasicFormats(); return true; }();
    juce::ignoreUnused(once);
    return m;
}

constexpr int kRing = 1 << 17;    // samples per channel, about 2.7 s at 48 kHz
constexpr int kChunk = 4096;      // samples rendered at once by the background thread
constexpr int kMargin = 2 * kChunk;
constexpr int kMaxFileChannels = 64;

/// Windowed sinc for the resampler: kZeros zero crossings on each side.
constexpr int kZeros = 16, kSteps = 512;
const std::vector<float>& sincTable() {
    static const std::vector<float> table = [] {
        std::vector<float> t((size_t)(kZeros * kSteps + 2), 0.0f);
        for (int i = 0; i <= kZeros * kSteps; ++i) {
            const double x = (double)i / kSteps, px = juce::MathConstants<double>::pi * x;
            const double w = x / kZeros; // Blackman window
            const double win = 0.42 + 0.5 * std::cos(juce::MathConstants<double>::pi * w) + 0.08 * std::cos(2.0 * juce::MathConstants<double>::pi * w);
            t[(size_t)i] = (float)((i == 0 ? 1.0 : std::sin(px) / px) * win);
        }
        return t;
    }();
    return table;
}

} // namespace

// ---------------------------------------------------------------------------------------

/// One file on the common timeline. The background thread writes, the audio thread reads.
class FilePlayer::Stream {
public:
    Stream(std::unique_ptr<juce::AudioFormatReader> reader, juce::String path, bool loops, double deviceRate)
        : file(std::move(path)), loop(loops), rate(deviceRate), reader_(std::move(reader)) {
        channels = juce::jlimit(1, kMaxFileChannels, (int)reader_->numChannels);
        length_ = juce::jmax((juce::int64)1, reader_->lengthInSamples);
        ratio_ = reader_->sampleRate / deviceRate;
        plain_ = std::abs(ratio_ - 1.0) < 1.0e-9;
        cutoff_ = ratio_ > 1.0 ? 1.0 / ratio_ : 1.0; // going down in rate: remove what no longer fits
        reach_ = plain_ ? 0 : (int)std::ceil(kZeros / cutoff_) + 2;
        if (!plain_) prepareWeights();
        ring_ = std::vector<std::atomic<float>>((size_t)channels * kRing);
        chunk_.setSize(channels, kChunk);
        window_.setSize(channels, 2 * ((int)std::ceil(kChunk * ratio_) + 2 * reach_ + 8));
    }

    const juce::String file;
    const bool loop;
    const double rate;
    int channels = 1;

    /// Background thread: fills the ring ahead of `pos`. True if there was something to do.
    bool fill(juce::int64 pos) {
        juce::int64 head = head_.load(std::memory_order_relaxed);
        if (pos > head || pos < start_.load(std::memory_order_relaxed) || pos < head - kRing) {
            // Jumped, or the disk fell behind: continue at the position that is needed now.
            epoch_.fetch_add(1, std::memory_order_acq_rel); // odd: the reader keeps out
            start_.store(pos, std::memory_order_relaxed);
            head_.store(pos, std::memory_order_relaxed);
            epoch_.fetch_add(1, std::memory_order_release);
            head = pos;
        }
        if (head + kChunk > pos + kRing - kMargin) return false;
        render(head);
        for (int c = 0; c < channels; ++c) {
            const float* src = chunk_.getReadPointer(c);
            std::atomic<float>* dst = &ring_[(size_t)c * kRing];
            for (int i = 0; i < kChunk; ++i) dst[(size_t)((head + i) & (kRing - 1))].store(src[i], std::memory_order_relaxed);
        }
        head_.store(head + kChunk, std::memory_order_release);
        return true;
    }

    /// Audio thread.
    bool covers(juce::int64 pos, int n) const noexcept {
        const uint32_t e = epoch_.load(std::memory_order_acquire);
        if ((e & 1u) != 0) return false;
        const juce::int64 head = head_.load(std::memory_order_acquire);
        return pos >= start_.load(std::memory_order_relaxed) && pos >= head - kRing && pos + n <= head;
    }

    /// Audio thread. channel 0 = mono mix. False (and silence) if the data is not there.
    bool read(juce::int64 pos, int channel, float* out, int n) const noexcept {
        const uint32_t e = epoch_.load(std::memory_order_acquire);
        bool ok = covers(pos, n) && channel <= channels;
        if (ok) {
            const int from = channel > 0 ? channel - 1 : 0, to = channel > 0 ? channel : channels;
            const float g = 1.0f / (float)(to - from);
            std::fill(out, out + n, 0.0f);
            for (int c = from; c < to; ++c) {
                const std::atomic<float>* src = &ring_[(size_t)c * kRing];
                for (int i = 0; i < n; ++i) out[i] += g * src[(size_t)((pos + i) & (kRing - 1))].load(std::memory_order_relaxed);
            }
            std::atomic_thread_fence(std::memory_order_acquire);
            ok = epoch_.load(std::memory_order_relaxed) == e;
        }
        if (!ok) std::fill(out, out + n, 0.0f);
        return ok;
    }

private:
    /// Reads n samples of the file from `from` on into `dst`. Positions run on past the end:
    /// a looping file starts over, any other is silent there.
    void readFile(juce::AudioBuffer<float>& dst, int dstStart, juce::int64 from, int n) {
        while (n > 0) {
            juce::int64 at = from;
            int len = n;
            bool silent = false;
            if (from < 0 && !loop) {
                silent = true;
                len = (int)juce::jmin((juce::int64)n, -from);
            } else if (loop) {
                at = from % length_;
                if (at < 0) at += length_;
                len = (int)juce::jmin((juce::int64)n, length_ - at);
            } else if (from >= length_) {
                silent = true;
            } else {
                len = (int)juce::jmin((juce::int64)n, length_ - from);
            }
            if (silent) {
                for (int c = 0; c < channels; ++c) dst.clear(c, dstStart, len);
            } else {
                std::array<float*, kMaxFileChannels> ptr{};
                for (int c = 0; c < channels; ++c) ptr[(size_t)c] = dst.getWritePointer(c, dstStart);
                // A file that vanished or is damaged turns silent.
                if (!reader_->read(ptr.data(), channels, at, len))
                    for (int c = 0; c < channels; ++c) dst.clear(c, dstStart, len);
                for (int c = 0; c < channels; ++c)
                    for (int i = 0; i < len; ++i)
                        if (!std::isfinite(ptr[(size_t)c][i])) ptr[(size_t)c][i] = 0.0f;
            }
            dstStart += len;
            from += len;
            n -= len;
        }
    }

    /// Makes the file samples [lo, hi) available in window_, reading on from the last call.
    void slideWindow(juce::int64 lo, juce::int64 hi) {
        if (lo < windowLo_ || lo > windowHi_) windowLo_ = windowHi_ = lo;
        if (hi - windowLo_ > window_.getNumSamples()) {
            const int keep = (int)(windowHi_ - lo), skip = (int)(lo - windowLo_);
            for (int c = 0; c < channels; ++c) {
                float* p = window_.getWritePointer(c);
                std::move(p + skip, p + skip + keep, p);
            }
            windowLo_ = lo;
        }
        if (hi > windowHi_) {
            readFile(window_, (int)(windowHi_ - windowLo_), windowHi_, (int)(hi - windowHi_));
            windowHi_ = hi;
        }
    }

    /// Fills chunk_ with the timeline samples from `pos` on.
    void render(juce::int64 pos) {
        if (plain_) return readFile(chunk_, 0, pos, kChunk);
        const double first = (double)pos * ratio_;
        const juce::int64 lo = (juce::int64)std::floor(first) - reach_;
        slideWindow(lo, (juce::int64)std::floor((double)(pos + kChunk - 1) * ratio_) + reach_ + 1);
        const int taps = 2 * reach_ - 1;
        for (int i = 0; i < kChunk; ++i) {
            const juce::int64 t = pos + i;
            juce::int64 base;
            const float* w;
            if (phases_ > 0) { // the usual rates: the same few weights over and over
                const juce::int64 k = t * step_;
                base = k / phases_;
                w = &weights_[(size_t)(k % phases_) * (size_t)taps];
            } else {
                const double x = (double)t * ratio_;
                base = (juce::int64)std::floor(x);
                computeWeights(x - (double)base, weights_.data());
                w = weights_.data();
            }
            const int at = (int)(base - reach_ + 1 - windowLo_);
            for (int c = 0; c < channels; ++c) {
                const float* src = window_.getReadPointer(c, at);
                float y = 0.0f;
                for (int k = 0; k < taps; ++k) y += w[k] * src[k];
                chunk_.setSample(c, i, y);
            }
        }
    }

    /// Weights of the file samples from base - reach_ + 1 on, for a position `frac` after base.
    void computeWeights(double frac, float* w) const {
        const auto& table = sincTable();
        const int taps = 2 * reach_ - 1;
        float sum = 0.0f;
        for (int k = 0; k < taps; ++k) {
            const double t = std::abs(frac + (double)(reach_ - 1 - k)) * cutoff_ * kSteps;
            w[k] = 0.0f;
            if (t < (double)(kZeros * kSteps)) {
                const int j = (int)t;
                const float f = (float)(t - j);
                w[k] = table[(size_t)j] + f * (table[(size_t)j + 1] - table[(size_t)j]);
            }
            sum += w[k];
        }
        if (sum != 0.0f) juce::FloatVectorOperations::multiply(w, 1.0f / sum, taps); // unity gain at DC
    }

    /// Whole-number rates: file rate / device rate = step_ / phases_ in lowest terms.
    void prepareWeights() {
        const int taps = 2 * reach_ - 1;
        const double a = reader_->sampleRate, b = rate;
        if (a == std::floor(a) && b == std::floor(b)) {
            const auto g = std::gcd((juce::int64)a, (juce::int64)b);
            if ((juce::int64)b / g <= 1024) {
                step_ = (juce::int64)a / g;
                phases_ = (juce::int64)b / g;
            }
        }
        weights_.resize((size_t)juce::jmax((juce::int64)1, phases_) * (size_t)taps);
        for (juce::int64 k = 0; k < phases_; ++k) computeWeights((double)k / (double)phases_, &weights_[(size_t)k * (size_t)taps]);
    }

    std::unique_ptr<juce::AudioFormatReader> reader_; // background thread
    juce::int64 length_ = 1;
    double ratio_ = 1.0, cutoff_ = 1.0;
    bool plain_ = true;
    int reach_ = 0;
    juce::AudioBuffer<float> chunk_, window_;
    juce::int64 windowLo_ = 0, windowHi_ = 0;
    std::vector<float> weights_; // one set per phase, or a scratch set if phases_ is 0
    juce::int64 step_ = 1, phases_ = 0;

    // Atomic samples: after a jump the writer may still overlap a late reader, which then
    // notices the changed epoch and drops the block.
    std::vector<std::atomic<float>> ring_;
    std::atomic<uint32_t> epoch_{0};
    std::atomic<juce::int64> start_{0}, head_{0}; // valid: [max(start, head - kRing), head)
};

// ---------------------------------------------------------------------------------------

FilePlayer::FilePlayer() : juce::Thread("Raumklang Dateien") {}

FilePlayer::~FilePlayer() { stopThread(4000); }

juce::String FilePlayer::wildcard() { return formats().getWildcardForAllFormats(); }

bool FilePlayer::canRead(const juce::String& path) {
    return formats().findFormatForFileExtension(juce::File::createFileWithoutCheckingPath(path).getFileExtension()) != nullptr;
}

FilePlayer::Info FilePlayer::probe(const juce::File& file) {
    Info r;
    if (!file.existsAsFile()) {
        r.error = rkui::tr("Datei nicht gefunden");
        return r;
    }
    const std::unique_ptr<juce::AudioFormatReader> reader(formats().createReaderFor(file));
    if (reader == nullptr || reader->numChannels == 0 || reader->lengthInSamples <= 0 || !(reader->sampleRate >= 1000.0 && reader->sampleRate <= 768000.0)) {
        r.error = rkui::tr("Datei lässt sich nicht lesen");
        return r;
    }
    r.ok = true;
    r.channels = juce::jmin(kMaxFileChannels, (int)reader->numChannels);
    r.sampleRate = reader->sampleRate;
    r.seconds = (double)reader->lengthInSamples / reader->sampleRate;
    return r;
}

void FilePlayer::prepare(double sampleRate) {
    if (sampleRate > 0.0) sampleRate_.store(sampleRate);
}

void FilePlayer::setTracks(const std::vector<Track>& tracks) {
    if (tracks == tracks_) return;
    tracks_ = tracks;
    rebuild();
}

void FilePlayer::rebuild() {
    const double rate = sampleRate_.load();
    if (builtRate_ > 0.0 && std::abs(rate - builtRate_) > 0.5) // same place in seconds
        seek_.store((juce::int64)std::llround((double)position_.load() * rate / builtRate_));
    builtRate_ = rate;

    std::vector<std::shared_ptr<Stream>> old, next;
    {
        const std::lock_guard<std::mutex> lock(streamsMutex_);
        old = streams_;
    }
    auto program = std::make_unique<Program>();
    program->sampleRate = rate;
    std::map<juce::String, Info> known; // a file with many channels feeds many sources
    infos_ = {};
    length_ = 0.0;
    anyTrack_ = false;
    allOnce_ = true;
    for (int s = 0; s < kSlots && s < (int)tracks_.size(); ++s) {
        const auto& t = tracks_[(size_t)s];
        if (t.path.isEmpty()) continue;
        const juce::File file = juce::File::createFileWithoutCheckingPath(t.path);
        if (known.count(t.path) == 0) known[t.path] = probe(file);
        const auto& info = infos_[(size_t)s] = known[t.path];
        if (!info.ok) continue;
        anyTrack_ = true;
        allOnce_ = allOnce_ && !t.loop;
        length_ = juce::jmax(length_, info.seconds);
        auto same = [&](const std::shared_ptr<Stream>& x) { return x->file == t.path && x->loop == t.loop && std::abs(x->rate - rate) < 0.5; };
        auto it = std::find_if(next.begin(), next.end(), same);
        if (it == next.end()) {
            const auto before = std::find_if(old.begin(), old.end(), same);
            if (before != old.end()) next.push_back(*before);
            else if (std::unique_ptr<juce::AudioFormatReader> reader{formats().createReaderFor(file)})
                next.push_back(std::make_shared<Stream>(std::move(reader), t.path, t.loop, rate));
            else continue;
            it = next.end() - 1;
        }
        program->slots[(size_t)s] = {(int)(it - next.begin()), juce::jlimit(0, (*it)->channels, t.channel)};
    }
    program->streams = next;
    {
        const std::lock_guard<std::mutex> lock(streamsMutex_);
        streams_ = next;
    }
    program_.publish(std::move(program));
    if (!anyTrack_) stop();
    else if (!isThreadRunning()) startThread(juce::Thread::Priority::high);
    notify();
}

void FilePlayer::maintain() {
    program_.collectGarbage();
    if (std::abs(sampleRate_.load() - builtRate_) > 0.5 && !tracks_.empty()) rebuild();
    if (anyTrack_ && allOnce_ && playing() && seek_.load() < 0 && positionSeconds() > length_ + 0.05) stop();
}

FilePlayer::Info FilePlayer::info(int slot) const { return slot >= 0 && slot < kSlots ? infos_[(size_t)slot] : Info(); }

bool FilePlayer::buffered() {
    const std::lock_guard<std::mutex> lock(streamsMutex_);
    const auto pos = position_.load();
    return std::all_of(streams_.begin(), streams_.end(), [pos](const auto& s) { return s->covers(pos, kMaxBlock); });
}

void FilePlayer::play() {
    if (anyTrack_) wantPlay_.store(true);
}

void FilePlayer::stop() {
    wantPlay_.store(false);
    seek_.store(0);
    notify();
}

double FilePlayer::positionSeconds() const noexcept {
    const juce::int64 s = seek_.load(); // a jump the audio thread has not taken yet
    return builtRate_ > 0.0 ? (double)(s >= 0 ? s : position_.load()) / builtRate_ : 0.0;
}

void FilePlayer::run() {
    while (!threadShouldExit()) {
        std::vector<std::shared_ptr<Stream>> list;
        {
            const std::lock_guard<std::mutex> lock(streamsMutex_);
            list = streams_;
        }
        // One chunk per file and round, so none starves while another catches up.
        bool busy = false;
        for (auto& s : list) {
            if (threadShouldExit()) return;
            busy = s->fill(position_.load()) || busy;
        }
        list.clear();
        if (!busy) wait(20);
    }
}

void FilePlayer::process(float* const* out, bool* active, int numSamples) noexcept {
    const int n = juce::jmin(numSamples, kMaxBlock);
    program_.acquire();
    const Program* p = program_.current();
    const double rate = sampleRate_.load(std::memory_order_relaxed);
    const bool want = wantPlay_.load(std::memory_order_relaxed);

    // A jump fades out first, then takes place in silence.
    const bool jump = seek_.load(std::memory_order_relaxed) >= 0;
    if (jump && gain_ <= 0.0f) {
        const juce::int64 to = seek_.exchange(-1);
        if (to >= 0) {
            pos_ = to;
            priming_ = true;
            primed_ = 0;
            position_.store(pos_);
        }
    }
    const bool usable = p != nullptr && std::abs(p->sampleRate - rate) < 0.5;
    if (priming_ && want && usable) {
        bool ready = true;
        for (const auto& s : p->streams) ready = ready && s->covers(pos_, kMaxBlock);
        primed_ += n;
        if (ready || (double)primed_ > 3.0 * rate) priming_ = false; // a file on a hanging drive does not hold up the rest
    }
    const float target = want && usable && !priming_ && seek_.load(std::memory_order_relaxed) < 0 ? 1.0f : 0.0f;
    const bool running = usable && (target > 0.0f || gain_ > 0.0f);
    const float step = (float)(1.0 / (0.01 * juce::jmax(1000.0, rate))); // 10 ms
    const float decay = (float)std::exp(-1.0 / (0.003 * juce::jmax(1000.0, rate)));

    bool dropout = false;
    for (int s = 0; s < kSlots; ++s) {
        auto& d = declick_[(size_t)s];
        const auto slot = p != nullptr ? p->slots[(size_t)s] : Program::Slot();
        active[s] = slot.stream >= 0;
        if (slot.stream < 0) {
            d = {};
            continue;
        }
        const bool ok = running && p->streams[(size_t)slot.stream]->read(pos_, slot.channel, out[s], n);
        if (!ok) std::fill(out[s], out[s] + n, 0.0f);
        dropout = dropout || (running && !ok);
        float g = gain_;
        for (int i = 0; i < n; ++i) {
            g = target > g ? juce::jmin(target, g + step) : juce::jmax(target, g - step);
            out[s][i] *= g;
        }
        // Data that starts or stops in the middle (dropout, file added while playing) glides.
        if (ok != d.jump) d.offset = d.last - out[s][0];
        d.jump = ok;
        if (d.offset != 0.0f) {
            for (int i = 0; i < n; ++i) {
                out[s][i] += d.offset;
                d.offset *= decay;
            }
            if (std::abs(d.offset) < 1.0e-6f) d.offset = 0.0f;
        }
        d.last = out[s][n - 1];
    }
    if (dropout) dropouts_.fetch_add(1, std::memory_order_relaxed);
    if (running) {
        const float change = step * (float)n;
        gain_ = target > gain_ ? juce::jmin(target, gain_ + change) : juce::jmax(target, gain_ - change);
        pos_ += n;
        position_.store(pos_);
    } else {
        gain_ = 0.0f;
    }
}

} // namespace rkapp
