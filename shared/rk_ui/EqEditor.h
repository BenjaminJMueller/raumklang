// Raumklang UI: the parametric equaliser of a source, a speaker or all speakers. A curve with
// one point per band to drag, and the values of the selected band as rows below it.
#pragma once

#include "Theme.h"
#include "Widgets.h"

#include <rk/eq.hpp>

#include <functional>

namespace rkui {

class EqCurve : public juce::Component, public juce::SettableTooltipClient {
public:
    EqCurve();
    void setSettings(const rk::EqSettings& s);
    void setSelected(int band);
    /// While dragging a point, and once at the end of the gesture.
    std::function<void(const rk::EqSettings&)> onChange;
    std::function<void()> onCommit;
    std::function<void(int)> onSelect;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    static constexpr int kHeight = 168;

private:
    juce::Rectangle<float> area() const;
    float xForHz(double hz) const;
    float yForDb(double db) const;
    juce::Point<float> handlePos(int band) const;
    int hitHandle(juce::Point<float> p) const;

    rk::EqSettings settings_;
    int selected_ = 0, hover_ = -1, drag_ = -1;
    bool moved_ = false;
    juce::Point<float> grab_; // pointer to handle, so a click never moves the point
};

/// Short text for a closed section, e.g. "3 Bänder" or "Aus".
juce::String eqSummary(const rk::EqSettings& s);

/// Adds a foldable EQ section to an inspector page. `get` and `set` reach the settings in the
/// scene (and must cope with a source or speaker that no longer exists), `commit` ends a gesture.
void addEqSection(FormPage& page, const juce::String& title, const juce::String& info, const juce::String& key,
                  std::function<rk::EqSettings()> get, std::function<void(const rk::EqSettings&)> set, std::function<void()> commit);

} // namespace rkui
