#pragma once

#include <rk_ui/Theme.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace rkapp {

/// The record button of the top bar: a red dot; while recording a red square with the time.
class RecordButton : public juce::Button {
public:
    RecordButton() : juce::Button("Aufnahme") { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

    static constexpr int kIdleWidth = 30, kRecordingWidth = 84;

    void setRecording(bool on, double seconds) {
        const juce::String text = on ? timeText(seconds) : juce::String();
        if (on == recording_ && text == text_) return;
        recording_ = on;
        text_ = text;
        repaint();
    }
    bool recording() const noexcept { return recording_; }

    static juce::String timeText(double seconds) {
        const int s = juce::jmax(0, (int)seconds);
        const juce::String mmss = juce::String(s / 60 % 60).paddedLeft('0', 2) + ":" + juce::String(s % 60).paddedLeft('0', 2);
        return s >= 3600 ? juce::String(s / 3600) + ":" + mmss : mmss;
    }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override {
        const auto& p = rkui::palette();
        const auto r = getLocalBounds().toFloat();
        const juce::Colour red(0xffff453a);
        if (recording_) {
            g.setColour(red.withAlpha(down ? 0.34f : highlighted ? 0.28f : 0.2f));
            g.fillRoundedRectangle(r, 8.0f);
        } else if (highlighted || down) {
            g.setColour(down ? p.select : p.hover);
            g.fillRoundedRectangle(r, 8.0f);
        }
        const auto mark = juce::Rectangle<float>(12.0f, 12.0f).withCentre({r.getX() + 15.0f, r.getCentreY()});
        g.setColour(isEnabled() ? red : p.text3);
        if (recording_) g.fillRoundedRectangle(mark.reduced(1.0f), 2.5f);
        else g.fillEllipse(mark);
        if (recording_) {
            g.setColour(p.text);
            g.setFont(rkui::uiFont(13.0f, true));
            g.drawText(text_, r.withTrimmedLeft(28.0f).withTrimmedRight(6.0f), juce::Justification::centredLeft);
        }
    }

private:
    bool recording_ = false;
    juce::String text_;
};

} // namespace rkapp
