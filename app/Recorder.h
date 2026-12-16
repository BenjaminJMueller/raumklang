#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <memory>
#include <vector>

namespace rkapp {

/// Records the speaker signals to WAV files (32 bit float, so nothing clips even with the
/// limiter off). The audio thread only copies into a ring; a background thread writes the
/// files. A disk that is too slow costs samples of the recording, never of the playback.
class Recorder : private juce::Thread {
public:
    struct Result {
        juce::Array<juce::File> files;
        double seconds = 0.0;
        juce::int64 droppedSamples = 0; ///< samples the disk could not take in time
        juce::String error;             ///< e.g. disk full; the files end where it happened
    };

    Recorder();
    ~Recorder() override;

    /// Message thread. `baseName` without extension. One file with all channels, or one
    /// mono file per channel named after `channelNames`. Returns an error text or empty.
    juce::String start(const juce::File& folder, const juce::String& baseName, int channels, double sampleRate,
                       bool oneFilePerChannel, const juce::StringArray& channelNames);
    /// Message thread: writes what is still in the ring and closes the files.
    Result stop();

    bool isRecording() const noexcept { return active_.load(std::memory_order_relaxed); }
    double seconds() const noexcept;
    int channels() const noexcept { return channels_; }
    /// Set when writing failed (disk full): the recording has stopped taking audio.
    bool failed() const noexcept { return failed_.load(std::memory_order_relaxed); }

    /// Audio thread, realtime safe: never blocks, never allocates. Channels that are missing
    /// or null are recorded as silence.
    void push(const float* const* channels, int numChannels, int numSamples) noexcept;

private:
    void run() override;
    void drain();

    juce::SpinLock lock_; // audio thread only tries it; held while the ring is set up or torn down
    std::atomic<bool> active_{false}, failed_{false};
    int channels_ = 0;
    double sampleRate_ = 48000.0;
    std::unique_ptr<juce::AbstractFifo> fifo_;
    juce::AudioBuffer<float> ring_;
    std::vector<std::unique_ptr<juce::AudioFormatWriter>> writers_; // one, or one per channel
    juce::Array<juce::File> files_;
    std::atomic<juce::int64> written_{0}, dropped_{0};
    juce::String error_;
};

} // namespace rkapp
