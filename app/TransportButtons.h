#pragma once

#include "RecordButton.h"

namespace rkapp {

/// Play or pause, stop and the time of the audio files, left of the record button. Only
/// shown while a source plays a file.
class TransportButtons : public juce::Component {
public:
    TransportButtons() {
        for (auto* b : {&play_, &stop_}) addAndMakeVisible(b);
        play_.onClick = [this] { if (onPlayPause) onPlayPause(); };
        stop_.onClick = [this] { if (onStop) onStop(); };
    }

    static constexpr int kWidth = 116, kButtonsWidth = 60;
    std::function<void()> onPlayPause, onStop;

    void set(bool playing, double seconds) {
        const juce::String text = RecordButton::timeText(seconds);
        if (playing == play_.pause && text == text_) return;
        play_.pause = playing;
        text_ = text;
        play_.repaint();
        repaint();
    }
    void setTooltips(const juce::String& play, const juce::String& stop) {
        play_.setTooltip(play);
        stop_.setTooltip(stop);
    }

    void resized() override {
        auto r = getLocalBounds();
        play_.setBounds(r.removeFromLeft(30));
        stop_.setBounds(r.removeFromLeft(30));
    }
    void paint(juce::Graphics& g) override {
        g.setColour(play_.pause ? rkui::palette().text : rkui::palette().text2);
        g.setFont(rkui::uiFont(13.0f, true));
        g.drawText(text_, getLocalBounds().withTrimmedLeft(66), juce::Justification::centredLeft);
    }

private:
    struct Button : juce::Button {
        explicit Button(bool isStop) : juce::Button(isStop ? "Stopp" : "Wiedergabe"), stop(isStop) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void paintButton(juce::Graphics& g, bool highlighted, bool down) override {
            const auto& p = rkui::palette();
            const auto r = getLocalBounds().toFloat();
            if (highlighted || down) {
                g.setColour(down ? p.select : p.hover);
                g.fillRoundedRectangle(r, 8.0f);
            }
            const auto m = juce::Rectangle<float>(12.0f, 12.0f).withCentre(r.getCentre());
            g.setColour(pause ? p.accent : p.text);
            if (stop) {
                g.setColour(p.text);
                g.fillRoundedRectangle(m.reduced(1.0f), 2.0f);
            } else if (pause) {
                g.fillRoundedRectangle(m.withWidth(4.0f), 1.2f);
                g.fillRoundedRectangle(m.withLeft(m.getRight() - 4.0f), 1.2f);
            } else {
                juce::Path t;
                t.addTriangle(m.getX() + 1.0f, m.getY(), m.getX() + 1.0f, m.getBottom(), m.getRight() + 0.5f, m.getCentreY());
                g.fillPath(t);
            }
        }
        const bool stop;
        bool pause = false;
    };
    Button play_{false}, stop_{true};
    juce::String text_{"00:00"};
};

} // namespace rkapp
