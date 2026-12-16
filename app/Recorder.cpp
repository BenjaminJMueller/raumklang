#include "Recorder.h"

#include <rk_ui/Strings.h>

namespace rkapp {

Recorder::Recorder() : juce::Thread("Raumklang Aufnahme") {}

Recorder::~Recorder() { stop(); }

double Recorder::seconds() const noexcept {
    return sampleRate_ > 0.0 ? (double)written_.load(std::memory_order_relaxed) / sampleRate_ : 0.0;
}

juce::String Recorder::start(const juce::File& folder, const juce::String& baseName, int channels, double sampleRate,
                             bool oneFilePerChannel, const juce::StringArray& channelNames) {
    stop();
    if (channels <= 0 || sampleRate <= 0.0) return rkui::tr("Kein Audiogerät offen");
    if (!folder.createDirectory()) return rkui::tr("Ordner lässt sich nicht anlegen") + ": " + folder.getFullPathName();

    juce::WavAudioFormat wav;
    std::vector<std::unique_ptr<juce::AudioFormatWriter>> writers;
    juce::Array<juce::File> files;
    auto open = [&](const juce::File& file, int numChannels) {
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
        if (auto* fos = dynamic_cast<juce::FileOutputStream*>(stream.get()); fos == nullptr || fos->failedToOpen()) return false;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
                                                      .withSampleRate(sampleRate)
                                                      .withNumChannels(numChannels)
                                                      .withBitsPerSample(32)
                                                      .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        if (writer == nullptr) return false;
        writers.push_back(std::move(writer));
        files.add(file);
        return true;
    };
    bool ok = true;
    if (oneFilePerChannel) {
        for (int c = 0; c < channels && ok; ++c) {
            juce::String name = c < channelNames.size() ? juce::File::createLegalFileName(channelNames[c]).trim() : juce::String();
            const juce::String number = juce::String(c + 1).paddedLeft('0', 2);
            // The number comes first, so the files sort in speaker order.
            ok = open(folder.getNonexistentChildFile(baseName + " " + number + (name.isNotEmpty() && name != juce::String(c + 1) ? " " + name : juce::String()), ".wav", false), 1);
        }
    } else {
        ok = open(folder.getNonexistentChildFile(baseName, ".wav", false), channels);
    }
    if (!ok) {
        writers.clear();
        for (const auto& f : files) f.deleteFile();
        return rkui::tr("Datei lässt sich nicht anlegen") + ": " + folder.getFullPathName();
    }

    {
        const juce::SpinLock::ScopedLockType sl(lock_);
        channels_ = channels;
        sampleRate_ = sampleRate;
        const int capacity = juce::jmax(16384, (int)(sampleRate * 3.0)); // three seconds of headroom for the disk
        ring_.setSize(channels, capacity, false, true, false);
        fifo_ = std::make_unique<juce::AbstractFifo>(capacity);
        writers_ = std::move(writers);
        files_ = files;
        written_.store(0);
        dropped_.store(0);
        error_.clear();
        failed_.store(false);
        active_.store(true);
    }
    startThread(juce::Thread::Priority::normal);
    return {};
}

Recorder::Result Recorder::stop() {
    Result r;
    if (fifo_ == nullptr) return r;
    {
        const juce::SpinLock::ScopedLockType sl(lock_); // the audio thread is not inside push() now
        active_.store(false);
    }
    stopThread(4000);
    drain(); // what arrived after the thread's last round
    for (auto& w : writers_)
        if (w != nullptr) w->flush();
    writers_.clear(); // closes the files and completes their headers
    r.files = files_;
    r.seconds = seconds();
    r.droppedSamples = dropped_.load();
    r.error = error_;
    {
        const juce::SpinLock::ScopedLockType sl(lock_);
        fifo_.reset();
        ring_.setSize(0, 0);
        files_.clear();
    }
    return r;
}

void Recorder::push(const float* const* channels, int numChannels, int numSamples) noexcept {
    if (!active_.load(std::memory_order_relaxed) || numSamples <= 0) return;
    const juce::SpinLock::ScopedTryLockType sl(lock_);
    if (!sl.isLocked() || !active_.load(std::memory_order_relaxed) || fifo_ == nullptr) return;
    if (fifo_->getFreeSpace() < numSamples) {
        dropped_.fetch_add(numSamples, std::memory_order_relaxed); // disk too slow: skip the block
        return;
    }
    const auto scope = fifo_->write(numSamples);
    for (int c = 0; c < channels_; ++c) {
        const float* src = (channels != nullptr && c < numChannels) ? channels[c] : nullptr;
        float* dst = ring_.getWritePointer(c);
        if (src != nullptr) {
            if (scope.blockSize1 > 0) juce::FloatVectorOperations::copy(dst + scope.startIndex1, src, scope.blockSize1);
            if (scope.blockSize2 > 0) juce::FloatVectorOperations::copy(dst + scope.startIndex2, src + scope.blockSize1, scope.blockSize2);
        } else {
            if (scope.blockSize1 > 0) juce::FloatVectorOperations::clear(dst + scope.startIndex1, scope.blockSize1);
            if (scope.blockSize2 > 0) juce::FloatVectorOperations::clear(dst + scope.startIndex2, scope.blockSize2);
        }
    }
}

void Recorder::run() {
    while (!threadShouldExit()) {
        drain();
        wait(40);
    }
}

void Recorder::drain() {
    if (fifo_ == nullptr || writers_.empty()) return;
    while (true) {
        const int ready = fifo_->getNumReady();
        if (ready <= 0) return;
        const auto scope = fifo_->read(ready);
        for (int part = 0; part < 2; ++part) {
            const int start = part == 0 ? scope.startIndex1 : scope.startIndex2;
            const int size = part == 0 ? scope.blockSize1 : scope.blockSize2;
            if (size <= 0 || failed_.load()) continue;
            bool ok = true;
            if (writers_.size() == 1 && channels_ >= 1 && writers_[0]->getNumChannels() == (unsigned int)channels_) {
                std::vector<const float*> ptrs((size_t)channels_);
                for (int c = 0; c < channels_; ++c) ptrs[(size_t)c] = ring_.getReadPointer(c) + start;
                ok = writers_[0]->writeFromFloatArrays(ptrs.data(), channels_, size);
            } else {
                for (int c = 0; c < channels_ && c < (int)writers_.size() && ok; ++c) {
                    const float* one = ring_.getReadPointer(c) + start;
                    ok = writers_[(size_t)c]->writeFromFloatArrays(&one, 1, size);
                }
            }
            if (ok) {
                written_.fetch_add(size, std::memory_order_relaxed);
            } else {
                error_ = rkui::tr("Schreiben fehlgeschlagen. Ist der Datenträger voll?");
                failed_.store(true);
                active_.store(false); // take no more audio; what is written stays
            }
        }
    }
}

} // namespace rkapp
