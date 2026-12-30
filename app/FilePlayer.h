#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <rk/rt_swap.hpp>

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace rkapp {

/// Plays audio files as sources. All files share one transport, so they start together and
/// stay aligned to the sample, also after a dropout. Each file loops at its own length or
/// plays once.
///
/// A background thread reads, decodes and resamples into a ring per file. The rings are
/// addressed by the position on the common timeline: the audio thread takes what belongs to
/// "now" and plays silence where the disk was too slow, it never waits.
///
/// Threads: setTracks(), maintain(), the transport and status() on the message thread,
/// process() on the audio thread, prepare() while no audio runs.
class FilePlayer : private juce::Thread {
public:
    static constexpr int kSlots = 64; // one per source

    /// What a source plays. An empty path means: no file.
    struct Track {
        juce::String path;
        int channel = 0; ///< 0 = all channels mixed to mono, 1.. = this channel of the file
        bool loop = true;
        bool operator==(const Track& o) const { return path == o.path && channel == o.channel && loop == o.loop; }
    };
    struct Info {
        bool ok = false;
        juce::String error; ///< in the UI language, empty if ok
        int channels = 0;
        double sampleRate = 0.0, seconds = 0.0;
    };

    FilePlayer();
    ~FilePlayer() override;

    /// Reads the header of a file.
    static Info probe(const juce::File& file);
    /// "*.wav;*.aif;..." for the file dialog, with every format this system can read.
    static juce::String wildcard();
    static bool canRead(const juce::String& path);

    void prepare(double sampleRate);
    /// Cheap when nothing changed. Files that stay in use keep playing without a gap.
    void setTracks(const std::vector<Track>& tracks);
    /// Message thread, regularly: frees what the audio thread is done with, follows a new
    /// sample rate, and rewinds when every file has played to its end.
    void maintain();
    Info info(int slot) const;
    bool anyTrack() const noexcept { return anyTrack_; }

    void play();
    void pause() { wantPlay_.store(false); }
    void stop(); ///< pauses and goes back to the start
    bool playing() const noexcept { return wantPlay_.load(); }
    double positionSeconds() const noexcept;
    double lengthSeconds() const noexcept { return length_; } ///< of the longest file
    /// Whether the next block of every file is ready (message thread).
    bool buffered();
    /// Blocks that had to stay silent because the disk was too slow.
    uint32_t takeDropouts() noexcept { return dropouts_.exchange(0); }

    /// Audio thread, realtime safe. Writes slot `s` to out[s] and sets active[s]; slots
    /// without a file stay untouched. At most kMaxBlock samples.
    static constexpr int kMaxBlock = 2048;
    void process(float* const* out, bool* active, int numSamples) noexcept;

private:
    class Stream;
    struct Program {
        double sampleRate = 0.0;
        std::vector<std::shared_ptr<Stream>> streams;
        struct Slot { int stream = -1, channel = 0; };
        std::array<Slot, kSlots> slots{};
    };
    void run() override;
    void rebuild();

    std::vector<Track> tracks_;
    double builtRate_ = 0.0, length_ = 0.0;
    bool anyTrack_ = false, allOnce_ = false;
    std::array<Info, kSlots> infos_{};

    rk::RtSwap<Program> program_;
    std::mutex streamsMutex_; // message and background thread only
    std::vector<std::shared_ptr<Stream>> streams_;

    std::atomic<double> sampleRate_{48000.0};
    std::atomic<bool> wantPlay_{false};
    std::atomic<juce::int64> seek_{-1};   // requested position, -1 = none
    std::atomic<juce::int64> position_{0}; // written by the audio thread
    std::atomic<uint32_t> dropouts_{0};

    // Audio thread.
    juce::int64 pos_ = 0;
    float gain_ = 0.0f;   // transport fade
    bool priming_ = true; // after a jump: wait until every file has data, so all start together
    int primed_ = 0;      // samples waited
    struct Declick { float last = 0.0f, offset = 0.0f; bool jump = false; };
    std::array<Declick, kSlots> declick_{};
};

} // namespace rkapp
