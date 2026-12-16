#include "HelpOverlay.h"

#include <cmath>

// The pictures of the built-in help. All drawn with the app's own colours and badges, so they
// follow the dark and the light theme and stay sharp at any scale.

namespace rkapp {

namespace {

using Rect = juce::Rectangle<float>;
using Pt = juce::Point<float>;
constexpr float kPi = 3.14159265f;

/// Point on a circle; 0° is up (front), positive angles go left like the app's azimuth.
Pt polar(Pt c, float radius, float degrees) {
    const float a = degrees * kPi / 180.0f;
    return {c.x - radius * std::sin(a), c.y - radius * std::cos(a)};
}

void label(juce::Graphics& g, const juce::String& text, Rect r, juce::Colour c, float size = 12.0f,
           juce::Justification j = juce::Justification::centred, bool bold = false) {
    g.setColour(c);
    g.setFont(rkui::uiFont(size, bold));
    g.drawText(text, r, j);
}

void arrow(juce::Graphics& g, Pt from, Pt to, juce::Colour c, float thickness = 1.6f) {
    g.setColour(c);
    juce::Path p;
    p.addArrow({from, to}, thickness, 8.0f, 8.0f);
    g.fillPath(p);
}

void listener(juce::Graphics& g, Pt c, const rkui::Palette& p) {
    g.setColour(p.text2);
    g.fillEllipse(Rect(12.0f, 12.0f).withCentre(c));
    juce::Path nose;
    nose.addTriangle(c.x - 4.0f, c.y - 6.0f, c.x + 4.0f, c.y - 6.0f, c.x, c.y - 12.0f);
    g.fillPath(nose);
}

/// Ring of numbered speakers around the listener; returns the speaker positions.
std::vector<Pt> speakerRing(juce::Graphics& g, Pt c, float radius, int count, const rkui::Palette& p, bool drawListener = true) {
    g.setColour(p.line);
    g.drawEllipse(Rect(radius * 2.0f, radius * 2.0f).withCentre(c), 1.0f);
    std::vector<Pt> pos;
    for (int i = 0; i < count; ++i) {
        const Pt s = polar(c, radius, 360.0f / static_cast<float>(count) * (static_cast<float>(i) + 0.5f));
        pos.push_back(s);
        rkui::drawNumberBadge(g, Rect(20.0f, 20.0f).withCentre(s), i + 1, p.accent);
    }
    if (drawListener) listener(g, c, p);
    return pos;
}

/// Soft glowing dots around a point: the app's sound particles in small.
void glow(juce::Graphics& g, Pt c, juce::Colour col, float radius) {
    juce::Random rnd(static_cast<int>(c.x * 13.0f + c.y * 7.0f));
    for (int i = 0; i < 46; ++i) {
        const float a = rnd.nextFloat() * 2.0f * kPi, d = radius * std::sqrt(rnd.nextFloat());
        const float size = 1.5f + 2.5f * rnd.nextFloat();
        g.setColour(col.withAlpha(0.55f * (1.0f - d / radius) + 0.08f));
        g.fillEllipse(Rect(size, size).withCentre({c.x + d * std::cos(a), c.y + d * std::sin(a)}));
    }
}

void box(juce::Graphics& g, Rect r, const juce::String& text, const rkui::Palette& p, bool strong = false) {
    g.setColour(strong ? p.accentSoft : p.group);
    g.fillRoundedRectangle(r, 9.0f);
    g.setColour(strong ? p.accent : p.lineStrong);
    g.drawRoundedRectangle(r.reduced(0.5f), 9.0f, 1.0f);
    label(g, text, r, p.text, 12.5f, juce::Justification::centred, strong);
}

// ---- the eight pictures ---------------------------------------------------------------------

void overview(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const rkui::Icon icons[4] = {rkui::Icon::Speaker, rkui::Icon::Source, rkui::Icon::Room, rkui::Icon::Output};
    const char* names[4] = {"Lautsprecher", "Quellen", "Raum", "Ausgabe"};
    const float w = juce::jmin(120.0f, (r.getWidth() - 3.0f * 36.0f) / 4.0f), total = 4.0f * w + 3.0f * 36.0f;
    float x = r.getCentreX() - total * 0.5f;
    for (int i = 0; i < 4; ++i) {
        const Rect cell(x, r.getCentreY() - 46.0f, w, 92.0f);
        const Rect ic = Rect(52.0f, 52.0f).withCentre({cell.getCentreX(), cell.getY() + 30.0f});
        g.setColour(p.accentSoft);
        g.fillRoundedRectangle(ic, 13.0f);
        rkui::drawIcon(g, icons[i], ic.withSizeKeepingCentre(26.0f, 26.0f), p.accent, 1.6f);
        label(g, juce::String(i + 1) + "  " + rkui::tr(names[i]), cell.withTop(cell.getBottom() - 24.0f), p.text, 13.0f, juce::Justification::centred, true);
        if (i < 3) arrow(g, {cell.getRight() + 6.0f, ic.getCentreY()}, {cell.getRight() + 30.0f, ic.getCentreY()}, p.text3);
        x += w + 36.0f;
    }
}

void speakers(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const Pt c(r.getCentreX() - 70.0f, r.getCentreY());
    const float radius = r.getHeight() * 0.5f - 18.0f;
    const auto pos = speakerRing(g, c, radius, 8, p);
    // Azimuth: from the front (0°) to speaker 2, positive to the left.
    g.setColour(p.text3);
    g.drawLine({c, polar(c, radius - 14.0f, 0.0f)}, 1.0f);
    g.drawLine({c, pos[1].withY(pos[1].y) + (c - pos[1]) * 0.16f}, 1.0f);
    juce::Path arc;
    arc.addCentredArc(c.x, c.y, radius * 0.45f, radius * 0.45f, 0.0f, -67.5f * kPi / 180.0f, 0.0f, true);
    g.setColour(p.accent);
    g.strokePath(arc, juce::PathStrokeType(1.6f));
    label(g, juce::String::fromUTF8("0°"), Rect(30.0f, 16.0f).withCentre(polar(c, radius * 0.62f, -11.0f)), p.text2, 11.0f);
    label(g, juce::String::fromUTF8("+68°"), Rect(40.0f, 16.0f).withCentre(polar(c, radius * 0.68f, 30.0f)), p.accent, 11.0f, juce::Justification::centred, true);
    // Subwoofer with its crossover.
    const Rect sub = Rect(26.0f, 26.0f).withCentre({r.getCentreX() + 92.0f, r.getCentreY() - 38.0f});
    g.setColour(p.warn);
    g.fillRoundedRectangle(sub, 6.0f);
    label(g, "S", sub, p.onAccent, 13.0f, juce::Justification::centred, true);
    label(g, rkui::tr("Subwoofer"), Rect(sub.getRight() + 8.0f, sub.getY(), 110.0f, sub.getHeight()), p.text, 12.5f, juce::Justification::centredLeft);
    juce::Path lp, hp;
    const Rect plot(sub.getX(), sub.getBottom() + 12.0f, 150.0f, 44.0f);
    lp.startNewSubPath(plot.getX(), plot.getY() + 6.0f);
    lp.cubicTo(plot.getX() + 60.0f, plot.getY() + 6.0f, plot.getX() + 62.0f, plot.getY() + 8.0f, plot.getX() + 96.0f, plot.getBottom());
    hp.startNewSubPath(plot.getRight(), plot.getY() + 6.0f);
    hp.cubicTo(plot.getRight() - 60.0f, plot.getY() + 6.0f, plot.getRight() - 62.0f, plot.getY() + 8.0f, plot.getRight() - 96.0f, plot.getBottom());
    g.setColour(p.warn);
    g.strokePath(lp, juce::PathStrokeType(1.8f));
    g.setColour(p.accent);
    g.strokePath(hp, juce::PathStrokeType(1.8f));
    g.setColour(p.line);
    g.drawLine(plot.getX(), plot.getBottom(), plot.getRight(), plot.getBottom(), 1.0f);
    label(g, rkui::tr("Trennfrequenz"), Rect(plot.getX(), plot.getBottom() + 5.0f, plot.getWidth(), 16.0f), p.text2, 11.0f);
}

void calibration(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const Pt c(r.getCentreX(), r.getCentreY());
    const float radius = r.getHeight() * 0.5f - 18.0f;
    const auto pos = speakerRing(g, c, radius, 8, p, false);
    // The sweep travels from speaker 1 to the microphone at the listening position.
    const Pt from = pos[0];
    const float dist = from.getDistanceFrom(c);
    for (int i = 1; i <= 4; ++i) {
        const float rr = dist * static_cast<float>(i) / 5.0f;
        const float towards = std::atan2(c.x - from.x, -(c.y - from.y));
        juce::Path arc;
        arc.addCentredArc(from.x, from.y, rr, rr, 0.0f, towards - 0.5f, towards + 0.5f, true);
        g.setColour(p.accent.withAlpha(1.0f - 0.18f * static_cast<float>(i)));
        g.strokePath(arc, juce::PathStrokeType(1.8f));
    }
    const Rect mic = Rect(24.0f, 24.0f).withCentre(c);
    g.setColour(p.ok);
    g.fillEllipse(mic);
    label(g, "M1", mic, p.onAccent, 10.5f, juce::Justification::centred, true);
    for (const Pt m : {Pt(c.x + 34.0f, c.y + 18.0f), Pt(c.x - 30.0f, c.y + 26.0f), Pt(c.x + 8.0f, c.y - 36.0f)}) {
        g.setColour(p.ok.withAlpha(0.45f));
        g.drawEllipse(Rect(16.0f, 16.0f).withCentre(m), 1.4f);
    }
}

void sources(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const Pt c(r.getCentreX(), r.getCentreY());
    const float radius = r.getHeight() * 0.5f - 18.0f;
    speakerRing(g, c, radius, 8, p);
    // Source 1 on a circular path, sources 2 and 3 placed.
    const float path = radius * 0.62f;
    juce::Path orbit;
    orbit.addEllipse(Rect(path * 2.0f, path * 2.0f).withCentre(c));
    const float dashes[2] = {4.0f, 5.0f};
    juce::Path dashed;
    juce::PathStrokeType(1.2f).createDashedStroke(dashed, orbit, dashes, 2);
    g.setColour(rkui::itemColour(0).withAlpha(0.7f));
    g.fillPath(dashed);
    const Pt s1 = polar(c, path, 50.0f), s2 = polar(c, radius * 0.5f, -80.0f), s3 = polar(c, radius * 0.3f, 170.0f);
    arrow(g, polar(c, path, 24.0f), polar(c, path, 14.0f), rkui::itemColour(0));
    int n = 0;
    for (const Pt s : {s1, s2, s3}) {
        glow(g, s, rkui::itemColour(n), 26.0f);
        rkui::drawNumberBadge(g, Rect(22.0f, 22.0f).withCentre(s), n + 1, rkui::itemColour(n), n == 0);
        ++n;
    }
}

void room(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const Rect plot = r.reduced(46.0f, 22.0f).withTrimmedBottom(14.0f);
    g.setColour(p.line);
    g.drawLine(plot.getX(), plot.getBottom(), plot.getRight(), plot.getBottom(), 1.0f);
    g.drawLine(plot.getX(), plot.getY(), plot.getX(), plot.getBottom(), 1.0f);
    // Direct sound, early reflections, cluster, tail.
    g.setColour(p.text);
    g.fillRect(Rect(plot.getX() + 14.0f, plot.getY() + 4.0f, 3.0f, plot.getHeight() - 4.0f));
    const float early[5] = {0.62f, 0.5f, 0.56f, 0.4f, 0.44f};
    for (int i = 0; i < 5; ++i) {
        const float x = plot.getX() + 56.0f + 17.0f * static_cast<float>(i) + (i % 2 ? 4.0f : 0.0f);
        g.setColour(p.accent);
        g.fillRect(Rect(x, plot.getBottom() - plot.getHeight() * early[i], 2.5f, plot.getHeight() * early[i]));
    }
    const float x0 = plot.getX() + 150.0f;
    juce::Path tail;
    tail.startNewSubPath(x0, plot.getBottom());
    for (float x = x0; x <= plot.getRight(); x += 2.0f) {
        const float t = (x - x0) / (plot.getRight() - x0);
        tail.lineTo(x, plot.getBottom() - plot.getHeight() * 0.5f * std::exp(-3.2f * t));
    }
    tail.lineTo(plot.getRight(), plot.getBottom());
    tail.closeSubPath();
    g.setColour(rkui::reverbColour().withAlpha(0.28f));
    g.fillPath(tail);
    g.setColour(rkui::reverbColour());
    g.strokePath(tail, juce::PathStrokeType(1.4f));
    const float y = plot.getBottom() + 4.0f;
    label(g, rkui::tr("Direktschall"), Rect(plot.getX() - 30.0f, y, 90.0f, 16.0f), p.text2, 11.0f);
    label(g, rkui::tr("Frühe Reflexionen"), Rect(plot.getX() + 40.0f, y, 110.0f, 16.0f), p.accent, 11.0f);
    label(g, rkui::tr("Nachhall"), Rect(x0, y, plot.getRight() - x0, 16.0f), rkui::reverbColour(), 11.0f);
    // Pre-delay between the direct sound and the first reflection.
    const float py = plot.getY() + 10.0f;
    g.setColour(p.text3);
    g.drawLine(plot.getX() + 20.0f, py, plot.getX() + 54.0f, py, 1.0f);
    label(g, rkui::tr("Pre-Delay"), Rect(plot.getX() + 20.0f, py - 16.0f, 90.0f, 14.0f), p.text2, 10.5f, juce::Justification::centredLeft);
}

void output(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const char* names[4] = {"Quellen", "Panning", "Kompressor", "Limiter"};
    const float w = juce::jmin(104.0f, (r.getWidth() - 200.0f) / 4.0f - 22.0f), h = 36.0f;
    float x = r.getX() + 16.0f;
    const float y = r.getCentreY() - h * 0.5f;
    for (int i = 0; i < 4; ++i) {
        box(g, {x, y, w, h}, rkui::tr(names[i]), p, i == 1);
        arrow(g, {x + w + 3.0f, r.getCentreY()}, {x + w + 19.0f, r.getCentreY()}, p.text3);
        x += w + 22.0f;
    }
    // Two destinations: the outputs of the interface, or headphones.
    const Rect top(x + 8.0f, r.getCentreY() - 46.0f, 150.0f, 36.0f), bottom = top.translated(0.0f, 56.0f);
    for (const auto& [rect, icon, text] : {std::tuple<Rect, rkui::Icon, const char*>{top, rkui::Icon::Speaker, "Lautsprecher"},
                                           std::tuple<Rect, rkui::Icon, const char*>{bottom, rkui::Icon::Headphones, "Kopfhörer"}}) {
        g.setColour(p.group);
        g.fillRoundedRectangle(rect, 9.0f);
        g.setColour(p.lineStrong);
        g.drawRoundedRectangle(rect.reduced(0.5f), 9.0f, 1.0f);
        rkui::drawIcon(g, icon, Rect(20.0f, 20.0f).withCentre({rect.getX() + 22.0f, rect.getCentreY()}), p.accent, 1.5f);
        label(g, rkui::tr(text), rect.withTrimmedLeft(40.0f), p.text, 12.5f, juce::Justification::centredLeft);
    }
    g.setColour(p.text3);
    g.drawLine(x - 2.0f, top.getCentreY(), x - 2.0f, bottom.getCentreY(), 1.2f);
    g.drawLine(x - 2.0f, top.getCentreY(), top.getX(), top.getCentreY(), 1.2f);
    g.drawLine(x - 2.0f, bottom.getCentreY(), bottom.getX(), bottom.getCentreY(), 1.2f);
}

void scenes(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const float w = 132.0f, h = r.getHeight() - 44.0f, gap = 64.0f;
    const float x0 = r.getCentreX() - w - gap * 0.5f;
    for (int i = 0; i < 2; ++i) {
        const Rect card(x0 + static_cast<float>(i) * (w + gap), r.getY() + 14.0f, w, h);
        g.setColour(p.stage);
        g.fillRoundedRectangle(card, 10.0f);
        g.setColour(i == 0 ? p.lineStrong : p.accent);
        g.drawRoundedRectangle(card.reduced(0.5f), 10.0f, i == 0 ? 1.0f : 1.6f);
        const Pt c(card.getCentreX(), card.getCentreY() - 2.0f);
        g.setColour(p.line);
        g.drawEllipse(Rect(h - 34.0f, h - 34.0f).withCentre(c), 1.0f);
        const float rad = (h - 34.0f) * 0.5f;
        const float az[2][3] = {{40.0f, -70.0f, 170.0f}, {120.0f, -20.0f, -140.0f}};
        for (int s = 0; s < 3; ++s)
            rkui::drawNumberBadge(g, Rect(16.0f, 16.0f).withCentre(polar(c, rad * (0.5f + 0.2f * static_cast<float>(s)), az[i][s])), s + 1, rkui::itemColour(s));
        label(g, rkui::tr("Szene") + " " + juce::String(i + 1), card.withTop(card.getBottom() + 4.0f).withHeight(18.0f), i == 0 ? p.text2 : p.text, 12.0f,
              juce::Justification::centred, i == 1);
    }
    const float mid = r.getY() + 14.0f + h * 0.5f;
    arrow(g, {x0 + w + 10.0f, mid}, {x0 + w + gap - 10.0f, mid}, p.accent, 2.0f);
    label(g, rkui::tr("Überblendzeit"), Rect(x0 + w - 20.0f, mid - 26.0f, gap + 40.0f, 16.0f), p.text2, 11.0f);
}

void plugins(juce::Graphics& g, Rect r, const rkui::Palette& p) {
    const float h = r.getHeight() - 36.0f, w = 190.0f, gap = 110.0f;
    const Rect daw(r.getCentreX() - w - gap * 0.5f, r.getY() + 18.0f, w, h), app = daw.translated(w + gap, 0.0f);
    for (const auto& [rect, title] : {std::pair<Rect, const char*>{daw, "DAW"}, std::pair<Rect, const char*>{app, "Raumklang"}}) {
        g.setColour(p.stage);
        g.fillRoundedRectangle(rect, 10.0f);
        g.setColour(p.lineStrong);
        g.drawRoundedRectangle(rect.reduced(0.5f), 10.0f, 1.0f);
        label(g, title, rect.withHeight(26.0f), p.text, 12.5f, juce::Justification::centred, true);
    }
    // Tracks with the source plugin in the DAW.
    for (int i = 0; i < 3; ++i) {
        const Rect track(daw.getX() + 12.0f, daw.getY() + 32.0f + 24.0f * static_cast<float>(i), daw.getWidth() - 24.0f, 18.0f);
        g.setColour(p.group);
        g.fillRoundedRectangle(track, 5.0f);
        g.setColour(rkui::itemColour(i));
        g.fillRoundedRectangle(track.withWidth(6.0f), 3.0f);
        label(g, "Raumklang Quelle", track.withTrimmedLeft(14.0f), p.text2, 10.5f, juce::Justification::centredLeft);
    }
    const Rect ret(daw.getX() + 12.0f, daw.getBottom() - 28.0f, daw.getWidth() - 24.0f, 18.0f);
    g.setColour(p.accentSoft);
    g.fillRoundedRectangle(ret, 5.0f);
    label(g, "Raumklang Return", ret.withTrimmedLeft(14.0f), p.text, 10.5f, juce::Justification::centredLeft);
    // The app with its speakers.
    speakerRing(g, {app.getCentreX(), app.getCentreY() + 10.0f}, juce::jmin(app.getHeight() * 0.5f - 28.0f, 44.0f), 6, p);
    const float yTo = daw.getY() + 54.0f, yBack = ret.getCentreY();
    arrow(g, {daw.getRight() + 8.0f, yTo}, {app.getX() - 8.0f, yTo}, p.accent, 2.0f);
    arrow(g, {app.getX() - 8.0f, yBack}, {daw.getRight() + 8.0f, yBack}, p.text3, 2.0f);
    label(g, rkui::tr("Spuren"), Rect(daw.getRight(), yTo - 20.0f, gap, 16.0f), p.accent, 11.0f);
    label(g, rkui::tr("Lautsprechersignale"), Rect(daw.getRight() - 10.0f, yBack - 20.0f, gap + 20.0f, 16.0f), p.text2, 11.0f);
}

} // namespace

void paintHelpPicture(juce::Graphics& g, juce::Rectangle<float> r, int topic) {
    const auto& p = rkui::palette();
    g.setColour(p.stage);
    g.fillRoundedRectangle(r, 12.0f);
    g.setColour(p.line);
    g.drawRoundedRectangle(r.reduced(0.5f), 12.0f, 1.0f);
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(r.toNearestInt());
    switch (topic) {
        case 0: overview(g, r, p); break;
        case 1: speakers(g, r, p); break;
        case 2: calibration(g, r, p); break;
        case 3: sources(g, r, p); break;
        case 4: room(g, r, p); break;
        case 5: output(g, r, p); break;
        case 6: scenes(g, r, p); break;
        case 7: plugins(g, r, p); break;
        default: break;
    }
}

} // namespace rkapp
