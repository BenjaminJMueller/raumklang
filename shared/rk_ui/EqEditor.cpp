#include "EqEditor.h"

#include "Strings.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

namespace rkui {
namespace {

constexpr double kRate = 48000.0;  // the curve is drawn for this rate
constexpr double kRangeDb = 18.0;

/// The band last worked on, per section, while the app runs.
std::map<juce::String, int>& selectedBands() {
    static std::map<juce::String, int> m;
    return m;
}

} // namespace

EqCurve::EqCurve() {
    setTooltip(tr("Punkte ziehen: seitlich die Frequenz, nach oben und unten der Gain. Doppelklick schaltet ein Band ein oder aus."));
}

void EqCurve::setSettings(const rk::EqSettings& s) {
    if (s == settings_) return;
    settings_ = s;
    repaint();
}

void EqCurve::setSelected(int band) {
    band = juce::jlimit(0, rk::kEqBands - 1, band);
    if (band == selected_) return;
    selected_ = band;
    repaint();
}

juce::Rectangle<float> EqCurve::area() const { return getLocalBounds().toFloat().reduced(10.0f, 10.0f).withTrimmedLeft(20.0f).withTrimmedBottom(16.0f); }

float EqCurve::xForHz(double hz) const {
    const auto a = area();
    return a.getX() + a.getWidth() * (float)(std::log(hz / rk::kEqMinHz) / std::log((double)rk::kEqMaxHz / rk::kEqMinHz));
}

float EqCurve::yForDb(double db) const {
    const auto a = area();
    return a.getCentreY() - a.getHeight() * 0.5f * (float)(db / kRangeDb);
}

juce::Point<float> EqCurve::handlePos(int band) const {
    const auto& b = settings_.bands[(size_t)band];
    return {xForHz(b.freqHz), yForDb(b.on && rk::eqHasGain(b.type) ? b.gainDb : 0.0f)};
}

int EqCurve::hitHandle(juce::Point<float> p) const {
    int best = -1;
    float dist = 13.0f;
    for (int b = 0; b < rk::kEqBands; ++b) {
        const float d = handlePos(b).getDistanceFrom(p) - (b == selected_ ? 4.0f : (settings_.bands[(size_t)b].on ? 2.0f : 0.0f)); // as they are drawn
        if (d < dist) { dist = d; best = b; }
    }
    return best;
}

void EqCurve::paint(juce::Graphics& g) {
    const Palette& p = palette();
    const auto card = getLocalBounds().toFloat();
    g.setColour(p.group);
    g.fillRoundedRectangle(card, 10.0f);
    g.setColour(p.line);
    g.drawRoundedRectangle(card.reduced(0.25f), 10.0f, 0.75f);

    const auto a = area();
    g.setFont(uiFont(10.5f));
    for (int db : {-12, 0, 12}) {
        const float y = yForDb(db);
        g.setColour(p.text.withAlpha(db == 0 ? 0.18f : 0.07f));
        g.drawHorizontalLine(juce::roundToInt(y), a.getX(), a.getRight());
        g.setColour(p.text3);
        g.drawText((db > 0 ? "+" : "") + juce::String(db).replace("-", juce::String(juce::CharPointer_UTF8("\xe2\x88\x92"))),
                   juce::Rectangle<float>(card.getX() + 2.0f, y - 7.0f, a.getX() - card.getX() - 6.0f, 14.0f), juce::Justification::centredRight);
    }
    const struct { double hz; const char* label; } grid[] = {{100.0, "100"}, {1000.0, "1k"}, {10000.0, "10k"}};
    for (const auto& f : grid) {
        const float x = xForHz(f.hz);
        g.setColour(p.text.withAlpha(0.07f));
        g.drawVerticalLine(juce::roundToInt(x), a.getY(), a.getBottom());
        g.setColour(p.text3);
        g.drawText(f.label, juce::Rectangle<float>(x - 20.0f, a.getBottom() + 4.0f, 40.0f, 14.0f), juce::Justification::centred);
    }

    const int n = juce::jmax(60, juce::roundToInt(a.getWidth() / 2.0f));
    auto curve = [&](auto response) {
        juce::Path path;
        for (int i = 0; i <= n; ++i) {
            const double hz = rk::kEqMinHz * std::pow((double)rk::kEqMaxHz / rk::kEqMinHz, (double)i / n);
            const juce::Point<float> pt(xForHz(hz), yForDb(juce::jlimit(-60.0, 60.0, response(hz))));
            if (i == 0) path.startNewSubPath(pt);
            else path.lineTo(pt);
        }
        return path;
    };
    auto filled = [&](juce::Path path) {
        path.lineTo(a.getRight(), yForDb(0.0));
        path.lineTo(a.getX(), yForDb(0.0));
        path.closeSubPath();
        return path;
    };
    {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(a.expanded(0.0f, 4.0f).toNearestInt());
        const auto& sel = settings_.bands[(size_t)selected_];
        if (sel.on) {
            g.setColour(p.accent.withAlpha(0.16f));
            g.fillPath(filled(curve([&](double hz) { return rk::eqBandResponseDb(sel, hz, kRate); })));
        }
        const bool any = settings_.numActive() > 0;
        g.setColour(any ? p.accent : p.text3);
        g.strokePath(curve([&](double hz) { return rk::eqResponseDb(settings_, hz, kRate); }),
                     juce::PathStrokeType(any ? 2.0f : 1.25f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // Bands that are off first, then the active ones, the selected point on top.
    std::array<int, rk::kEqBands> order;
    std::iota(order.begin(), order.end(), 0);
    auto rank = [this](int b) { return b == selected_ ? 2 : (settings_.bands[(size_t)b].on ? 1 : 0); };
    std::stable_sort(order.begin(), order.end(), [&](int x, int y) { return rank(x) < rank(y); });
    for (int b : order) {
        const bool on = settings_.bands[(size_t)b].on, strong = b == selected_ || b == hover_;
        const auto r = juce::Rectangle<float>(17.0f, 17.0f).withCentre(handlePos(b));
        g.setColour(p.side);
        g.fillEllipse(r);
        g.setColour(on ? p.accent : p.group);
        g.fillEllipse(r);
        g.setColour(strong ? p.text : (on ? p.accent : p.text3));
        g.drawEllipse(r.reduced(0.75f), b == selected_ ? 2.0f : 1.25f);
        g.setFont(uiFont(10.5f, true));
        g.setColour(on ? p.onAccent : (strong ? p.text : p.text2));
        g.drawText(juce::String(b + 1), r, juce::Justification::centred);
    }
}

void EqCurve::mouseMove(const juce::MouseEvent& e) {
    const int h = hitHandle(e.position);
    if (h == hover_) return;
    hover_ = h;
    setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

void EqCurve::mouseExit(const juce::MouseEvent&) {
    hover_ = -1;
    repaint();
}

void EqCurve::mouseDown(const juce::MouseEvent& e) {
    moved_ = false;
    drag_ = hitHandle(e.position);
    if (drag_ < 0) return;
    grab_ = e.position - handlePos(drag_);
    setSelected(drag_);
    if (onSelect) onSelect(drag_);
}

void EqCurve::mouseDrag(const juce::MouseEvent& e) {
    if (drag_ < 0 || (!moved_ && e.getDistanceFromDragStart() < 3)) return;
    moved_ = true;
    const auto a = area();
    const auto pt = e.position - grab_;
    auto& b = settings_.bands[(size_t)drag_];
    const double pos = juce::jlimit(0.0, 1.0, (double)((pt.x - a.getX()) / a.getWidth()));
    b.freqHz = (float)(rk::kEqMinHz * std::pow((double)rk::kEqMaxHz / rk::kEqMinHz, pos));
    if (rk::eqHasGain(b.type)) {
        const double db = (a.getCentreY() - pt.y) / (a.getHeight() * 0.5f) * kRangeDb;
        b.gainDb = (float)(juce::roundToInt(juce::jlimit(-kRangeDb, kRangeDb, db) * 10.0) / 10.0);
    }
    b.on = true;
    repaint();
    if (onChange) onChange(settings_);
}

void EqCurve::mouseUp(const juce::MouseEvent&) {
    const bool changed = drag_ >= 0 && moved_;
    drag_ = -1;
    moved_ = false;
    if (changed && onCommit) onCommit();
}

void EqCurve::mouseDoubleClick(const juce::MouseEvent& e) {
    const int h = hitHandle(e.position);
    if (h < 0) return;
    settings_.bands[(size_t)h].on = !settings_.bands[(size_t)h].on;
    repaint();
    if (onChange) onChange(settings_);
    if (onCommit) onCommit();
}

// ---------------------------------------------------------------------------------------

juce::String eqSummary(const rk::EqSettings& s) {
    const int n = s.numActive();
    return n == 0 ? tr("Aus") : juce::String(n) + " " + (n == 1 ? tr("Band") : tr("Bänder"));
}

void addEqSection(FormPage& page, const juce::String& title, const juce::String& info, const juce::String& key,
                  std::function<rk::EqSettings()> get, std::function<void(const rk::EqSettings&)> set, std::function<void()> commit) {
    page.addSection(title, info, key, [get] { return eqSummary(get()); });

    auto* curve = page.add(std::make_unique<EqCurve>(), EqCurve::kHeight);
    juce::StringArray numbers;
    for (int b = 0; b < rk::kEqBands; ++b) numbers.add(juce::String(b + 1));
    auto* band = page.add(std::make_unique<Segmented>(numbers, false), 32);
    band->setTooltip(tr("Band"));
    auto* on = page.add(std::make_unique<juce::ToggleButton>(tr("Band aktiv")), 28);
    auto* type = page.add(std::make_unique<ChoiceRow>(tr("Filter"),
        juce::StringArray{tr("Glocke"), "Low Shelf", "High Shelf", tr("Hochpass"), tr("Tiefpass")}), 36);
    auto* freq = page.add(std::make_unique<ParamSlider>(tr("Frequenz"), rk::kEqMinHz, rk::kEqMaxHz, 1, "Hz", 0, 1000), 32);
    freq->setSkewForCentre(630.0);
    freq->slider().getProperties().set("origin", (double)rk::kEqMinHz); // the track fills from the left
    auto* gain = page.add(std::make_unique<ParamSlider>("Gain", -rk::kEqMaxGainDb, rk::kEqMaxGainDb, 0.1, "dB", 1, 0), 32);
    auto* q = page.add(std::make_unique<ParamSlider>(tr("Güte (Q)"), rk::kEqMinQ, rk::kEqMaxQ, 0.01, "", 2, 0.71), 32);
    q->setSkewForCentre(1.0);
    q->setTooltip(tr("Hohe Werte wirken schmal, niedrige breit. 0,71 ergibt beim Hochpass und Tiefpass keinen Buckel an der Grenzfrequenz."));
    auto* reset = page.add(makeButton(tr("EQ zurücksetzen"), false, false), 30);

    auto selected = [key] { return juce::jlimit(0, rk::kEqBands - 1, selectedBands()[key]); };
    // Shows the settings in every control; nothing here calls back.
    auto show = [=] {
        const auto s = get();
        const auto& b = s.bands[(size_t)selected()];
        curve->setSettings(s);
        curve->setSelected(selected());
        band->setSelected(selected());
        on->setToggleState(b.on, juce::dontSendNotification);
        type->box().setSelectedItemIndex((int)b.type, juce::dontSendNotification);
        freq->setValue(b.freqHz);
        gain->setValue(rk::eqHasGain(b.type) ? b.gainDb : 0.0f);
        gain->setEnabled(rk::eqHasGain(b.type));
        q->setValue(b.q);
        reset->setEnabled(s != rk::EqSettings());
    };
    auto edit = [=](std::function<void(rk::EqBand&)> f) {
        auto s = get();
        f(s.bands[(size_t)selected()]);
        set(s);
        show();
    };
    if (selectedBands().count(key) == 0) {
        int first = 2;
        const auto s = get();
        for (int b = rk::kEqBands - 1; b >= 0; --b)
            if (s.bands[(size_t)b].on) first = b;
        selectedBands()[key] = first;
    }
    show();

    curve->onSelect = [=](int b) { selectedBands()[key] = b; show(); };
    curve->onChange = [=](const rk::EqSettings& s) { set(s); show(); };
    curve->onCommit = commit;
    band->onChange = [=](int b) { selectedBands()[key] = b; show(); };
    on->onClick = [=] {
        const bool v = on->getToggleState();
        edit([v](rk::EqBand& b) { b.on = v; });
        commit();
    };
    type->onChange = [=](int t) {
        edit([t](rk::EqBand& b) { b.type = (rk::EqType)juce::jlimit(0, (int)rk::EqType::count - 1, t); b.on = true; });
        commit();
    };
    freq->onChange = [=](double v) { edit([v](rk::EqBand& b) { b.freqHz = (float)v; b.on = true; }); };
    gain->onChange = [=](double v) { edit([v](rk::EqBand& b) { b.gainDb = (float)v; b.on = true; }); };
    q->onChange = [=](double v) { edit([v](rk::EqBand& b) { b.q = (float)v; b.on = true; }); };
    freq->onCommit = gain->onCommit = q->onCommit = commit;
    reset->onClick = [=] { set({}); show(); commit(); };
}

} // namespace rkui
