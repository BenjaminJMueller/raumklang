#pragma once

#include <rk_ui/Strings.h>
#include <rk_ui/Theme.h>
#include <rk_ui/Widgets.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace rkapp {

/// One help topic. The body is plain text: a line starting with "# " is a subheading,
/// every other line a paragraph.
struct HelpTopic { juce::String title, body; };

/// The topics of the built-in help, in the current language.
std::vector<HelpTopic> helpTopics();
/// Draws the picture of a topic (index into helpTopics()) into the given area.
void paintHelpPicture(juce::Graphics& g, juce::Rectangle<float> area, int topic);

/// The built-in help: topics on the left, the text of the chosen topic on the right.
class HelpOverlay : public juce::Component {
public:
    std::function<void()> onClose;

    HelpOverlay() : topics_(helpTopics()) {
        close_ = rkui::makeButton(rkui::tr("Schließen"), true);
        close_->onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible(*close_);
        view_.setViewedComponent(&text_, false);
        view_.setScrollBarsShown(true, false);
        view_.setScrollBarThickness(8);
        addAndMakeVisible(view_);
        setWantsKeyboardFocus(true);
        setTopic(0);
    }

    int numTopics() const { return static_cast<int>(topics_.size()); }
    int topic() const { return topic_; }
    void setTopic(int index) {
        if (topics_.empty()) return;
        topic_ = juce::jlimit(0, numTopics() - 1, index);
        layoutText();
        view_.setViewPosition(0, 0);
        repaint();
    }

    juce::Rectangle<int> card() const {
        return getLocalBounds().withSizeKeepingCentre(juce::jmin(960, getWidth() - 48), juce::jmin(700, getHeight() - 48));
    }

    void paint(juce::Graphics& g) override {
        const auto& p = rkui::palette();
        g.fillAll(juce::Colours::black.withAlpha(0.5f));
        const auto c = card().toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(c.translated(0, 10).expanded(4), 16.0f);
        g.setColour(p.bar);
        g.fillRoundedRectangle(c, 14.0f);
        g.setColour(p.lineStrong);
        g.drawRoundedRectangle(c.reduced(0.25f), 14.0f, 0.75f);
        auto side = sideArea();
        g.setColour(p.text);
        g.setFont(rkui::uiFont(18.0f, true));
        g.drawText(rkui::tr("Hilfe"), side.removeFromTop(kHeader).reduced(10, 0), juce::Justification::centredLeft);
        for (int i = 0; i < numTopics(); ++i) {
            const auto row = rowBounds(i).toFloat();
            if (i == topic_) {
                g.setColour(p.select);
                g.fillRoundedRectangle(row, 8.0f);
            } else if (i == hover_) {
                g.setColour(p.hover);
                g.fillRoundedRectangle(row, 8.0f);
            }
            g.setColour(i == topic_ ? p.text : p.text2);
            g.setFont(rkui::uiFont(14.0f, i == topic_));
            g.drawText(topics_[static_cast<size_t>(i)].title, row.reduced(10.0f, 0.0f), juce::Justification::centredLeft);
        }
        g.setColour(p.line);
        g.fillRect(juce::Rectangle<float>(static_cast<float>(sideArea().getRight() + kGap / 2), c.getY() + 16.0f, 1.0f, c.getHeight() - 32.0f));
    }

    void resized() override {
        auto c = card().reduced(kPad);
        c.removeFromLeft(kSide + kGap);
        close_->setBounds(c.removeFromBottom(34).removeFromRight(120));
        c.removeFromBottom(10);
        view_.setBounds(c);
        layoutText();
    }

    void mouseMove(const juce::MouseEvent& e) override {
        const int h = rowAt(e.getPosition());
        if (h != hover_) { hover_ = h; repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override {
        if (hover_ != -1) { hover_ = -1; repaint(); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!card().contains(e.getPosition())) {
            if (onClose) onClose();
            return;
        }
        const int r = rowAt(e.getPosition());
        if (r >= 0) setTopic(r);
    }
    bool keyPressed(const juce::KeyPress& k) override {
        if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); }
        else if (k == juce::KeyPress::downKey) setTopic(topic_ + 1);
        else if (k == juce::KeyPress::upKey) setTopic(topic_ - 1);
        return true;
    }

private:
    static constexpr int kPad = 20, kSide = 190, kGap = 24, kHeader = 44, kRow = 34;

    /// The chosen topic inside the scrolling view: title, picture, lead text, one card per section.
    struct TextPane : juce::Component {
        struct Section { juce::String heading; juce::TextLayout text; float height = 0.0f; };
        static constexpr float kPicture = 190.0f, kCardPad = 14.0f, kCardGap = 10.0f, kRight = 14.0f;
        int topic = 0;
        juce::String title;
        juce::TextLayout lead;
        std::vector<Section> sections;

        /// Lays the topic out for the given width and returns the height it needs.
        int layout(const HelpTopic& t, int index, int width) {
            const auto& p = rkui::palette();
            topic = index;
            title = t.title;
            sections.clear();
            const float w = static_cast<float>(width) - kRight;
            juce::AttributedString leadText;
            leadText.setLineSpacing(4.0f);
            juce::StringArray lines;
            lines.addLines(t.body);
            for (const auto& line : lines) {
                if (line.startsWith("# ")) {
                    sections.push_back({line.substring(2), {}, 0.0f});
                } else if (line.isNotEmpty()) {
                    if (sections.empty()) {
                        leadText.append(line + "\n", rkui::uiFont(15.0f), p.text);
                    } else {
                        juce::AttributedString a;
                        a.setLineSpacing(4.0f);
                        a.append(line, rkui::uiFont(14.0f), p.text2);
                        auto& sec = sections.back();
                        sec.text.createLayout(a, w - 2.0f * kCardPad);
                        sec.height = kCardPad + 22.0f + sec.text.getHeight() + kCardPad;
                    }
                }
            }
            lead.createLayout(leadText, w);
            float h = 36.0f + kPicture + 16.0f;
            if (lead.getNumLines() > 0) h += lead.getHeight() + 14.0f;
            for (const auto& sec : sections) h += sec.height + kCardGap;
            return static_cast<int>(std::ceil(h)) + 8;
        }

        void paint(juce::Graphics& g) override {
            const auto& p = rkui::palette();
            auto r = getLocalBounds().toFloat().withTrimmedRight(kRight);
            g.setColour(p.text);
            g.setFont(rkui::uiFont(22.0f, true));
            g.drawText(title, r.removeFromTop(36.0f), juce::Justification::topLeft);
            paintHelpPicture(g, r.removeFromTop(kPicture), topic);
            r.removeFromTop(16.0f);
            if (lead.getNumLines() > 0) {
                lead.draw(g, r.removeFromTop(lead.getHeight()));
                r.removeFromTop(14.0f);
            }
            for (const auto& sec : sections) {
                auto card = r.removeFromTop(sec.height);
                r.removeFromTop(kCardGap);
                g.setColour(p.group);
                g.fillRoundedRectangle(card, 10.0f);
                g.setColour(p.line);
                g.drawRoundedRectangle(card.reduced(0.5f), 10.0f, 1.0f);
                card = card.reduced(kCardPad);
                g.setColour(p.text);
                g.setFont(rkui::uiFont(15.0f, true));
                g.drawText(sec.heading, card.removeFromTop(22.0f), juce::Justification::topLeft);
                sec.text.draw(g, card);
            }
        }
    };

    juce::Rectangle<int> sideArea() const { return card().reduced(kPad).removeFromLeft(kSide); }
    juce::Rectangle<int> rowBounds(int i) const {
        auto s = sideArea();
        s.removeFromTop(kHeader);
        return s.removeFromTop(kRow * (i + 1)).removeFromBottom(kRow).reduced(0, 1);
    }
    int rowAt(juce::Point<int> pos) const {
        for (int i = 0; i < numTopics(); ++i)
            if (rowBounds(i).contains(pos)) return i;
        return -1;
    }

    void layoutText() {
        if (topics_.empty() || view_.getWidth() <= 0) return;
        const int h = text_.layout(topics_[static_cast<size_t>(topic_)], topic_, view_.getWidth());
        text_.setSize(view_.getWidth(), h);
        text_.repaint();
    }

    std::vector<HelpTopic> topics_;
    int topic_ = 0, hover_ = -1;
    TextPane text_;
    juce::Viewport view_;
    std::unique_ptr<juce::TextButton> close_;
};

} // namespace rkapp
