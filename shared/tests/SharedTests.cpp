// Tests for the document model: round trips and robustness against broken files.
#include <juce_gui_extra/juce_gui_extra.h>
#include <FilePlayer.h>
#include <Recorder.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <rk_ui/Scene.h>
#include <rk_ui/Sofa.h>
#include <rk_ui/Pages.h>
#include <rk_ui/StageView.h>
#include <rk_ui/Strings.h>
#include <rk_ui/Snapshots.h>
#include <rk_ui/SpeakerList.h>
#include <rk_ui/Survey.h>
#include <rk_ui/ReverbPanel.h>
#include <rk_ui/Visuals.h>
#include <rk_ui/Widgets.h>

#include <random>

namespace {

int failures = 0;
#define EXPECT(cond)                                                                 \
    do {                                                                             \
        if (!(cond)) {                                                               \
            ++failures;                                                              \
            std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
        }                                                                            \
    } while (0)

void roundTrip() {
    rkui::Scene s;
    s.name = juce::String::fromUTF8("Gew\xc3\xb6lbe Probe");
    s.presetId = "donut";
    s.innerCount = 6;
    s.outerRadius = 7.5f;
    rkui::regenerateLayout(s);
    s.layout.speakers[2].gainDb = -3.5f;
    s.layout.speakers[3].delayMs = 4.25f;
    s.layout.speakers[1].isSubwoofer = true;
    s.reverb.decaySec = 3.3f;
    s.headphones = true;
    for (int i = 0; i < 5; ++i) {
        rkui::SourceInfo src;
        src.name = "Q" + juce::String(i);
        src.position = {float(i), 2.0f, 0.5f};
        src.test = rkui::TestSignal::Clicks;
        src.motion = static_cast<rkui::Motion>(i % rkui::kNumMotions);
        s.sources.push_back(src);
    }
    s.sources[1].yawDeg = 135.0f;
    s.sources[1].directivity = 0.8f;
    s.sources[1].doppler = true;
    s.sources[2].subSendDb = -6.5f;
    s.sources[3].file = "/tmp/Regen.wav";
    s.sources[3].fileChannel = 2;
    s.sources[3].fileLoop = false;
    s.playOnOpen = true;
    s.bassManagement = true;
    s.crossoverHz = 110.0f;
    s.subLevelDb = -2.0f;
    rkui::assignSourceIds(s); // the app does this before it saves
    rkui::Scene back;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(s), back));
    EXPECT(back.name == s.name);
    {
        // Snapshot fade turns the short way: 170 -> -170 passes 180, not 0.
        rkui::Scene from = s, mid = s;
        from.sources[1].yawDeg = 170.0f;
        rkui::Snapshot to = rkui::captureSnapshot(s, {}, "x", 1.0f);
        to.sources[1].yawDeg = -170.0f;
        rkui::blendSnapshot(mid, from, to, 0.5f);
        EXPECT(std::abs(std::abs(mid.sources[1].yawDeg) - 180.0f) < 0.01f);
    }
    EXPECT(back.presetId == "donut");
    EXPECT(back.innerCount == 6);
    EXPECT(back.layout.speakers.size() == s.layout.speakers.size());
    EXPECT(std::abs(back.layout.speakers[2].gainDb + 3.5f) < 1e-5f);
    EXPECT(std::abs(back.layout.speakers[3].delayMs - 4.25f) < 1e-5f);
    EXPECT(back.layout.speakers[1].isSubwoofer);
    EXPECT(std::abs(back.reverb.decaySec - 3.3f) < 1e-5f);
    EXPECT(back.headphones);
    EXPECT(back.sources.size() == 5);
    EXPECT(back.sources[3].position.x == 3.0f);
    EXPECT(back.sources[4].test == rkui::TestSignal::Clicks);
    EXPECT(std::abs(back.sources[1].yawDeg - 135.0f) < 1e-4f);
    EXPECT(std::abs(back.sources[1].directivity - 0.8f) < 1e-4f);
    EXPECT(back.sources[1].doppler && !back.sources[0].doppler);
    EXPECT(std::abs(back.sources[2].subSendDb + 6.5f) < 1e-4f);
    EXPECT(back.sources[0].subSendDb <= -79.9f); // default: off
    EXPECT(back.sources[3].file == "/tmp/Regen.wav" && back.sources[3].fileChannel == 2 && !back.sources[3].fileLoop && back.playOnOpen);
    EXPECT(back.sources[0].file.isEmpty() && back.sources[0].fileLoop);
    EXPECT(back.bassManagement);
    EXPECT(std::abs(back.crossoverHz - 110.0f) < 1e-4f);
    EXPECT(std::abs(back.subLevelDb + 2.0f) < 1e-4f);
    for (int i = 0; i < 5; ++i) EXPECT(back.sources[(size_t)i].motion == s.sources[(size_t)i].motion);
    EXPECT(rkui::sceneToJson(back) == rkui::sceneToJson(s));
    EXPECT(back.effectivePanner() == rk::PannerKind::DBAP);
    // Binaural: the engine gets the virtual layout around the head, the scene keeps its speakers.
    EXPECT(!back.binaural);
    s.binaural = true;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(s), back));
    EXPECT(back.binaural);
    const auto cfg = back.engineConfig();
    EXPECT(cfg.outputMode == rk::OutputMode::Headphones);
    EXPECT(cfg.layout.speakers.size() == 19);
    EXPECT(back.layout.speakers.size() == s.layout.speakers.size());
    back.headphones = false;
    EXPECT(back.engineConfig().layout.speakers.size() == s.layout.speakers.size());
}

void rejectsGarbage() {
    rkui::Scene s;
    const char* bad[] = {"", "{", "[]", "null", "42", "{\"format\":\"other\"}", "\xff\xfe\x00", "{\"format\":\"raumklang\",\"layout\":7}"};
    int accepted = 0;
    for (const char* b : bad) accepted += rkui::sceneFromJson(juce::String::fromUTF8(b), s) ? 1 : 0;
    EXPECT(accepted == 1); // only the last one is a (useless but valid) raumklang file
}

void clampsHostileValues() {
    const juce::String json = R"({"format":"raumklang","version":1,
        "layout":{"speakers":[{"position":[1e30,"x",null],"gainDb":1e9,"delayMs":-5,"group":99999},
                              {"position":[1,2]}, 17, {"aim":[NaN]}]},
        "reverb":{"decaySec":-1,"size":1e20,"wetDb":"loud"},
        "presetParams":{"count":-3,"outerCount":1e12},
        "sources":[{"input":-7,"test":99,"position":[0,0,0],"spread":5,"orbitSpeed":1e30}]})";
    rkui::Scene s;
    EXPECT(rkui::sceneFromJson(json, s) || true); // NaN is not valid JSON: may fail, must not crash
    juce::var v = juce::JSON::parse(json.replace("NaN", "0"));
    s = rkui::sceneFromVar(v);
    EXPECT(s.layout.speakers.size() == 3);
    for (const auto& sp : s.layout.speakers) {
        EXPECT(rk::isFinite(sp.position));
        EXPECT(sp.gainDb <= 12.0f);
        EXPECT(sp.delayMs >= 0.0f);
        EXPECT(sp.group <= 63);
    }
    EXPECT(s.reverb.decaySec >= 0.2f);
    EXPECT(s.reverb.size <= 2.0f);
    EXPECT(s.ringCount >= 1);
    EXPECT(s.outerCount <= rk::kMaxSpeakers);
    EXPECT(s.sources.size() == 1);
    EXPECT(s.sources[0].inputChannel == 0);
    EXPECT(static_cast<int>(s.sources[0].test) <= 3);
    EXPECT(s.sources[0].spread <= 1.0f);
}

void fuzzJson() {
    std::mt19937 rng(11);
    const juce::String base = rkui::sceneToJson(rkui::Scene{});
    for (int i = 0; i < 3000; ++i) {
        juce::String t = base;
        const int edits = 1 + int(rng() % 8);
        for (int e = 0; e < edits; ++e) {
            const int pos = int(rng() % (unsigned)juce::jmax(1, t.length()));
            const char repl[] = {'{', '}', '[', ']', '"', ',', ':', '-', '9', 'e', 'x', ' ', '0'};
            t = t.substring(0, pos) + juce::String::charToString((juce::juce_wchar)repl[rng() % sizeof(repl)]) + t.substring(pos + int(rng() % 3));
        }
        rkui::Scene s;
        if (rkui::sceneFromJson(t, s)) {
            rk::EngineConfig c = s.engineConfig();
            EXPECT(c.layout.speakers.size() <= (size_t)rk::kMaxSpeakers);
            for (const auto& sp : c.layout.speakers) EXPECT(rk::isFinite(sp.position));
        }
    }
}

void presetsAndAlign() {
    for (const auto& id : rkui::presetIds()) {
        rkui::Scene s;
        s.presetId = id;
        const bool generated = rkui::regenerateLayout(s);
        EXPECT(generated == (id != "custom"));
        EXPECT(!s.layout.speakers.empty());
        EXPECT(rkui::presetName(id).isNotEmpty());
    }
    rk::SpeakerLayout l = rk::presets::stereo(2.0f);
    l.speakers[1].position = l.speakers[1].position * 0.5f; // R at 1 m, L at 2 m
    rkui::alignDistances(l);
    EXPECT(l.speakers[0].delayMs == 0.0f);
    EXPECT(std::abs(l.speakers[1].delayMs - 1000.0f / rk::kSpeedOfSound) < 0.01f);
    EXPECT(std::abs(l.speakers[1].gainDb + 6.02f) < 0.05f);
}

void atomicWrite() {
    auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("raumklang-test.json");
    EXPECT(rkui::writeFileAtomically(f, "hello"));
    EXPECT(f.loadFileAsString() == "hello");
    EXPECT(rkui::writeFileAtomically(f, "world"));
    EXPECT(f.loadFileAsString() == "world");
    f.deleteFile();
}

void translations() {
    rkui::setLanguage(rkui::Language::English);
    EXPECT(rkui::tr("Lautsprecher") == "Speakers");
    EXPECT(rkui::tr("Unbekannt") == "Unbekannt");
    EXPECT(rkui::num(3.5, 1) == "3.5");
    rkui::setLanguage(rkui::Language::German);
    EXPECT(rkui::tr("Höhe") == juce::String::fromUTF8("H\xc3\xb6he"));
    EXPECT(rkui::num(3.5, 1) == "3,5");
}

} // namespace

// Spectrum analyser: a 1 kHz sine lands in the right band near 0 dB; garbage is harmless.
// With RK_PREVIEW_DIR set, also renders the stage and the reverb view to PNG for a visual check.
// Free speaker angles: the donut's inner ring faces outwards (180 deg), round trips hold.
void speakerAngles() {
    const auto d = rk::presets::donut(4, 1.0f, 8, 5.0f);
    for (const auto& sp : d.speakers) {
        const auto a = rkui::aimAngles(sp);
        const bool inner = rk::length(sp.position) < 2.0f;
        EXPECT(std::abs(std::abs(a.first) - (inner ? 180.0f : 0.0f)) < 0.5f);
    }
    rk::Speaker sp;
    sp.position = rk::toCartesian({30.0f, 0.0f, 3.0f});
    for (float rot : {-170.0f, -45.0f, 0.0f, 20.0f, 90.0f, 179.0f})
        for (float tilt : {-60.0f, 0.0f, 35.0f}) {
            rkui::setAimAngles(sp, rot, tilt);
            const auto a = rkui::aimAngles(sp);
            EXPECT(std::abs(a.first - rot) < 0.01f);
            EXPECT(std::abs(a.second - tilt) < 0.01f);
        }
}

void visuals() {
    rkui::SpectrumAnalyzer an;
    std::vector<float> x(rkui::SpectrumAnalyzer::kSize);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float)std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * (double)i / 48000.0);
    an.process(x.data(), 48000.0);
    int best = 0;
    for (int b = 1; b < rkui::SpectrumAnalyzer::kBands; ++b)
        if (an.bandsDb()[(size_t)b] > an.bandsDb()[(size_t)best]) best = b;
    const float f = rkui::SpectrumAnalyzer::bandFrequency(best);
    EXPECT(f > 850.0f && f < 1180.0f);
    EXPECT(an.bandsDb()[(size_t)best] > -9.0f && an.bandsDb()[(size_t)best] < 3.0f);
    std::fill(x.begin(), x.end(), std::numeric_limits<float>::quiet_NaN());
    an.process(x.data(), 48000.0);
    for (float v : an.bandsDb()) EXPECT(std::isfinite(v));

    const juce::String dir = juce::SystemStats::getEnvironmentVariable("RK_PREVIEW_DIR", {});
    if (dir.isEmpty()) return;
    rkui::setDarkMode(true);
    rkui::Scene sc;
    sc.presetId = "dome";
    rkui::regenerateLayout(sc);
    for (int i = 0; i < 4; ++i) {
        rkui::SourceInfo si;
        si.name = "Q" + juce::String(i + 1);
        si.position = rk::toCartesian({-140.0f + 85.0f * (float)i, i == 2 ? 35.0f : 0.0f, 2.2f});
        si.spread = i == 1 ? 0.3f : 0.0f;
        sc.sources.push_back(si);
    }
    for (int proj = 0; proj < 3; ++proj) {
        rkui::StageView st;
        st.setBounds(0, 0, 850, 780);
        st.setScene(sc);
        st.setProjection(static_cast<rkui::StageView::Projection>(proj));
        st.setSelectedSource(-1);
        st.setAmbience(0.7f);
        // Speaker levels as the engine would produce them from the four sources.
        const float srcLvl[4] = {0.9f, 0.6f, 0.8f, 0.5f};
        rk::Panner pan;
        pan.prepare(sc.layout, sc.effectivePanner(), {sc.dbapRolloffDb, sc.dbapBlur, sc.dbapDirectivity}, 3);
        std::vector<float> spk(sc.layout.speakers.size(), 0.0f);
        float gains[rk::kMaxSpeakers];
        for (int i = 0; i < 4; ++i) {
            pan.compute({sc.sources[(size_t)i].position, sc.sources[(size_t)i].spread}, gains);
            for (size_t m = 0; m < spk.size(); ++m) spk[m] += gains[m] * gains[m] * srcLvl[i];
        }
        for (auto& v : spk) v = std::min(1.0f, std::sqrt(v) * 0.95f + 0.04f); // plus a little reverb everywhere
        st.setSpeakerLevels(spk);
        st.setSourceLevels({0.0f, 0.0f, 0.0f, 0.0f});
        st.setSourceLevels({0.9f, 0.6f, 0.8f, 0.5f});
        st.setCoach("2", "Quellen im Raum platzieren", "Ziehen verschiebt sie.");
        juce::Image img(juce::Image::RGB, 850 * 2, 780 * 2, true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(2.0f));
        st.paintEntireComponent(g, true);
        juce::File out = juce::File(dir).getChildFile("stage-" + juce::String(proj) + ".png");
        out.deleteFile();
        juce::FileOutputStream os(out);
        juce::PNGImageFormat().writeImageToStream(img, os);
    }
    rkui::ReverbPanel rv;
    rv.setBounds(0, 0, 900, 760);
    rv.setParams(rkui::roomPresets()[2].params, rkui::roomPresets()[2].wetDb);
    rv.setCoach("3", "Raum einstellen", juce::String::fromUTF8("Raumtyp wählen, dann die Punkte im Bild ziehen."));
    rkui::SpectrumAnalyzer an2;
    for (int frame = 0; frame < 40; ++frame) { // a little melody so the waterfall moves
        const double f1 = 110.0 * std::pow(2.0, (double)((frame / 6) % 4) * 3.0 / 12.0);
        for (size_t i = 0; i < x.size(); ++i) {
            const double t = (double)(i + (size_t)frame * 1600) / 48000.0;
            const double env = 0.6 + 0.4 * std::sin(frame * 0.5);
            x[i] = (float)(env * (0.3 * std::sin(2.0 * juce::MathConstants<double>::pi * f1 * t) + 0.12 * std::sin(2.0 * juce::MathConstants<double>::pi * f1 * 3.0 * t) +
                                  0.05 * std::sin(2.0 * juce::MathConstants<double>::pi * f1 * 7.0 * t)) +
                           0.02 * ((double)(((i + (size_t)frame * 977) * 2654435761u) % 1000) / 500.0 - 1.0));
        }
        an2.process(x.data(), 48000.0);
        rv.setBands(an2.bandsDb());
    }
    juce::Image img(juce::Image::ARGB, 900 * 2, 760 * 2, true);
    juce::Graphics g(img);
    g.fillAll(rkui::palette().side);
    g.addTransform(juce::AffineTransform::scale(2.0f));
    rv.paintEntireComponent(g, true);
    juce::File out = juce::File(dir).getChildFile("reverb.png");
    out.deleteFile();
    juce::FileOutputStream os(out);
    juce::PNGImageFormat().writeImageToStream(img, os);
}

void surveys() {
    // Round trip.
    rkui::Survey sv;
    sv.source = "iPhone 15 Pro (LiDAR)";
    sv.listenerHeight = 1.15f;
    for (int i = 0; i < 4; ++i) {
        rkui::SurveySpeaker sp;
        sp.name = juce::String(i + 1);
        sp.position = rk::toCartesian({90.0f * i, 10.0f, 3.0f});
        sp.aim = rk::normalized(-sp.position);
        sp.confidence = 0.8f;
        sv.speakers.push_back(sp);
    }
    rkui::Survey back;
    juce::String err;
    EXPECT(rkui::surveyFromJson(rkui::surveyToJson(sv), back, err));
    EXPECT(back.speakers.size() == 4);
    EXPECT(std::abs(back.listenerHeight - 1.15f) < 1e-5f);
    EXPECT(rk::length(back.speakers[2].position - sv.speakers[2].position) < 1e-4f);

    // Broken and hostile files are rejected or cleaned, never crash.
    for (const char* bad : {"", "null", "[]", "{\"format\":\"raumklang\"}", "{\"format\":\"raumklang-survey\",\"version\":1}",
                            "{\"format\":\"raumklang-survey\",\"version\":9,\"speakers\":[]}",
                            "{\"format\":\"raumklang-survey\",\"version\":1,\"frame\":\"arkit\",\"speakers\":[{\"position\":[1,2,3]}]}",
                            "{\"format\":\"raumklang-survey\",\"version\":1,\"speakers\":[{\"position\":[1,2]}, {\"position\":\"x\"}, 5]}"}) {
        rkui::Survey s2;
        juce::String e2;
        EXPECT(!rkui::surveyFromJson(bad, s2, e2));
        EXPECT(e2.isNotEmpty());
    }
    {
        rkui::Survey s2;
        juce::String e2;
        const char* mixed = "{\"format\":\"raumklang-survey\",\"version\":1,\"listenerHeight\":1e400,\"speakers\":["
                            "{\"position\":[1,2,3],\"aim\":[0,0,0],\"confidence\":7},"
                            "{\"position\":[1e9,2,3]},{\"position\":[0,3,1],\"aim\":[\"a\",1,2]}]}";
        EXPECT(rkui::surveyFromJson(mixed, s2, e2));
        EXPECT(s2.speakers.size() == 2);
        EXPECT(s2.speakers[0].confidence == 1.0f);
        EXPECT(rk::length(s2.speakers[0].aim) == 0.0f);
        EXPECT(std::isfinite(s2.listenerHeight));
    }
    // Fuzz: random mutations of a valid file.
    {
        const juce::String good = rkui::surveyToJson(sv);
        std::mt19937 rng(99);
        for (int k = 0; k < 3000; ++k) {
            juce::String t = good;
            const int edits = 1 + (int)(rng() % 6);
            for (int e = 0; e < edits; ++e) {
                const int pos = (int)(rng() % (unsigned)juce::jmax(1, t.length()));
                const juce::juce_wchar c = (juce::juce_wchar)(" -9.e[]{},:\"0Ea"[rng() % 15]);
                t = t.substring(0, pos) + juce::String::charToString(c) + t.substring(pos + 1);
            }
            rkui::Survey s3;
            juce::String e3;
            if (rkui::surveyFromJson(t, s3, e3)) {
                rk::SpeakerLayout l = rk::presets::ring(4, 2.0f);
                rk::SpeakerLayout copy = rkui::applySurvey(l, s3, (rkui::SurveyMatch)(k % 3)).layout;
                EXPECT(!rk::sanitize(copy));
            }
        }
    }

    // Applying: in order, by distance, as a new layout. Gains and delays of the layout stay.
    rk::SpeakerLayout ring = rk::presets::ring(4, 3.0f);
    ring.speakers[1].gainDb = -4.0f;
    ring.speakers[1].delayMs = 2.5f;
    rkui::Survey shifted = sv;
    std::rotate(shifted.speakers.begin(), shifted.speakers.begin() + 1, shifted.speakers.end());
    const auto inOrder = rkui::applySurvey(ring, shifted, rkui::SurveyMatch::InOrder);
    EXPECT(rk::length(inOrder.layout.speakers[0].position - sv.speakers[1].position) < 1e-4f);
    EXPECT(inOrder.layout.speakers[1].gainDb == -4.0f);
    EXPECT(inOrder.layout.speakers[1].delayMs == 2.5f);
    rk::SpeakerLayout planned;
    for (int i = 0; i < 4; ++i) {
        rk::Speaker sp;
        sp.position = sv.speakers[(size_t)i].position * 1.1f;
        planned.speakers.push_back(sp);
    }
    const auto nearest = rkui::applySurvey(planned, shifted, rkui::SurveyMatch::Nearest);
    for (int i = 0; i < 4; ++i) EXPECT(rk::length(nearest.layout.speakers[(size_t)i].position - sv.speakers[(size_t)i].position) < 1e-4f);
    EXPECT(nearest.unmatchedMeasured == 0);
    // Facing the listener becomes "towards the listener" (aim zero).
    EXPECT(rk::length(nearest.layout.speakers[0].aim) < 1e-6f);
    const auto repl = rkui::applySurvey(rk::presets::ring(8, 2.0f), sv, rkui::SurveyMatch::Replace);
    EXPECT(repl.layout.speakers.size() == 4);
    // A donut speaker facing outwards keeps its measured direction.
    rkui::Survey out = sv;
    out.speakers[0].aim = rk::normalized(out.speakers[0].position);
    const auto o2 = rkui::applySurvey(ring, out, rkui::SurveyMatch::InOrder);
    EXPECT(rk::dot(o2.layout.speakers[0].aimDirection(), rk::normalized(out.speakers[0].position)) > 0.99f);
    // Fewer measured than planned: the rest stays where it was.
    rkui::Survey two = sv;
    two.speakers.resize(2);
    const auto partial = rkui::applySurvey(ring, two, rkui::SurveyMatch::InOrder);
    EXPECT(partial.updated[2] == 0 && partial.updated[1] == 1);
    EXPECT(partial.layout.speakers[3].position == ring.speakers[3].position);

    // Proposals: options choose what is taken over; donut aims follow the new position.
    rk::SpeakerLayout donut = rk::presets::donut(4, 1.0f, 8, 5.0f);
    rkui::Proposal pr;
    pr.speakers.resize(donut.speakers.size());
    pr.speakers[0].hasPosition = true;
    pr.speakers[0].position = rk::toCartesian({90.0f, 20.0f, 1.3f});
    pr.speakers[0].hasDelay = true;
    pr.speakers[0].delayMs = 3.0f;
    pr.speakers[0].hasGain = true;
    pr.speakers[0].gainDb = -2.0f;
    pr.speakers[5].hasPosition = true;
    pr.speakers[5].position = {std::nanf(""), 0, 0};
    const auto all = rkui::applyProposal(donut, pr, {});
    EXPECT(rk::length(all.speakers[0].position - pr.speakers[0].position) < 1e-5f);
    EXPECT(rk::dot(all.speakers[0].aimDirection(), rk::normalized(rk::Vec3{all.speakers[0].position.x, all.speakers[0].position.y, 0})) > 0.99f);
    EXPECT(all.speakers[0].delayMs == 3.0f && all.speakers[0].gainDb == -2.0f);
    EXPECT(all.speakers[5].position == donut.speakers[5].position); // NaN ignored
    rkui::ProposalOptions only;
    only.positions = false;
    only.levels = false;
    const auto delaysOnly = rkui::applyProposal(donut, pr, only);
    EXPECT(delaysOnly.speakers[0].position == donut.speakers[0].position);
    EXPECT(delaysOnly.speakers[0].delayMs == 3.0f && delaysOnly.speakers[0].gainDb == 0.0f);
    const auto fromPhone = rkui::proposalFromSurvey(ring, two, rkui::SurveyMatch::InOrder);
    EXPECT(fromPhone.speakers.size() == 4 && fromPhone.speakers[0].hasPosition && !fromPhone.speakers[3].hasPosition);
    const auto replaced = rkui::applyProposal(ring, rkui::proposalFromSurvey(ring, two, rkui::SurveyMatch::Replace), {});
    EXPECT(replaced.speakers.size() == 2);
}

void snapshots() {
    rkui::Scene s;
    rkui::SourceInfo a;
    a.name = "Gesang";
    a.position = rk::toCartesian({170.0f, 0.0f, 3.0f});
    a.gainDb = -6.0f;
    s.sources.push_back(a);
    s.reverbWetDb = -10.0f;
    std::vector<rkui::DawTrackState> daw{{"Bass", 30.0f, 0.0f, 2.0f}};
    s.snapshots.push_back(rkui::captureSnapshot(s, daw, "Strophe", 3.0f));

    // Round trip through the project file.
    rkui::Scene back;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(s), back));
    EXPECT(back.snapshots.size() == 1);
    if (back.snapshots.size() == 1) {
        const auto& sn = back.snapshots[0];
        EXPECT(sn.name == "Strophe");
        EXPECT(std::abs(sn.fadeSec - 3.0f) < 1e-4f);
        EXPECT(sn.sources.size() == 1 && std::abs(sn.sources[0].gainDb + 6.0f) < 1e-4f);
        EXPECT(sn.daw.size() == 1 && sn.daw[0].name == "Bass" && std::abs(sn.daw[0].azimuthDeg - 30.0f) < 1e-3f);
        EXPECT(std::abs(sn.reverbWetDb + 10.0f) < 1e-4f);
    }

    // Fading from 170 deg to -170 deg goes through the back (180), not through the front.
    rkui::Snapshot target = s.snapshots[0];
    target.sources[0].position = rk::toCartesian({-170.0f, 0.0f, 3.0f});
    target.sources[0].gainDb = 0.0f;
    target.sources[0].mute = true;
    rkui::Scene mid;
    rkui::blendSnapshot(mid, s, target, 0.5f);
    const rk::Polar pm = rk::toPolar(mid.sources[0].position);
    EXPECT(std::abs(std::abs(pm.azimuthDeg) - 180.0f) < 0.5f);
    EXPECT(std::abs(pm.distance - 3.0f) < 0.01f);
    EXPECT(std::abs(mid.sources[0].gainDb + 3.0f) < 1e-3f);
    EXPECT(mid.sources[0].mute); // switches right away
    rkui::Scene start;
    rkui::blendSnapshot(start, s, target, 0.0f);
    EXPECT(!start.sources[0].mute);
    EXPECT(rkui::fadeCurve(0.0f) == 0.0f && rkui::fadeCurve(1.0f) == 1.0f && std::abs(rkui::fadeCurve(0.5f) - 0.5f) < 1e-6f);

    // Hostile snapshot data is clamped, never NaN.
    const char* bad = R"({"format":"raumklang","version":1,"snapshots":[{"name":7,"fadeSec":"x","sources":[{"gainDb":1e30}],
        "reverb":{"decaySec":-4},"daw":[{"name":"T","azimuth":1e9,"distance":-3},{"azimuth":1}],"masterGainDb":null}, 5, "x"]})";
    rkui::Scene h;
    EXPECT(rkui::sceneFromJson(juce::String(bad), h));
    EXPECT(h.snapshots.size() == 1);
    if (h.snapshots.size() == 1) {
        const auto& sn = h.snapshots[0];
        EXPECT(sn.sources.size() == 1 && sn.sources[0].gainDb <= 12.0f);
        EXPECT(sn.reverb.decaySec >= 0.2f);
        EXPECT(sn.daw.size() == 1 && sn.daw[0].azimuthDeg <= 180.0f && sn.daw[0].distance >= 0.0f);
        EXPECT(std::isfinite(sn.fadeSec));
    }
}

/// Writes a WAV file whose channel c holds f(c, i).
juce::File writeWav(const juce::File& f, int channels, double rate, int length, const std::function<float(int, int)>& fn) {
    juce::AudioBuffer<float> b(channels, length);
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < length; ++i) b.setSample(c, i, fn(c, i));
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(f);
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(rate).withNumChannels(channels).withBitsPerSample(32)
                                             .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
    EXPECT(w != nullptr && w->writeFromAudioSampleBuffer(b, 0, length));
    return f;
}

struct PlayerRig {
    static constexpr int kBlock = 512;
    std::vector<std::vector<float>> buf = std::vector<std::vector<float>>(rkapp::FilePlayer::kSlots, std::vector<float>(kBlock));
    std::vector<float*> ptr;
    bool active[rkapp::FilePlayer::kSlots] = {};
    PlayerRig() { for (auto& b : buf) ptr.push_back(b.data()); }
    /// Renders until `n` samples were played, appending slot s to out[s]. Leading silence
    /// (waiting for the disk) is skipped, so index 0 is the first sample of the files.
    std::vector<std::vector<float>> run(rkapp::FilePlayer& p, int n, int slots) {
        std::vector<std::vector<float>> out((size_t)slots);
        for (int guard = 0; (int)out[0].size() < n && guard < 20000; ++guard) {
            for (int w = 0; w < 5000 && !p.buffered(); ++w) juce::Thread::sleep(1); // the test runs faster than real time
            const double before = p.positionSeconds();
            p.process(ptr.data(), active, kBlock);
            if (p.positionSeconds() <= before) { juce::Thread::sleep(1); continue; }
            for (int s = 0; s < slots; ++s) out[(size_t)s].insert(out[(size_t)s].end(), buf[(size_t)s].begin(), buf[(size_t)s].end());
        }
        EXPECT((int)out[0].size() >= n);
        return out;
    }
};

void filePlayer() {
    using rkapp::FilePlayer;
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("rk-files", "");
    EXPECT(dir.createDirectory());
    // Two files of different length, sample values that name their position.
    const auto a = writeWav(dir.getChildFile("a.wav"), 2, 48000.0, 10007, [](int c, int i) { return (c == 0 ? 1.0f : -1.0f) * (float)(i + 1) / 20000.0f; });
    const auto b = writeWav(dir.getChildFile("b.wav"), 1, 48000.0, 3001, [](int, int i) { return (float)(i + 1) / 20000.0f; });
    auto near = [](float x, float y) { return std::abs(x - y) < 1.0e-5f; };
    const int skip = 1000; // after the fade-in

    EXPECT(FilePlayer::probe(a).ok && FilePlayer::probe(a).channels == 2);
    EXPECT(!FilePlayer::probe(dir.getChildFile("fehlt.wav")).ok);
    const auto junk = dir.getChildFile("kaputt.wav");
    junk.replaceWithText("RIFF nonsense");
    EXPECT(!FilePlayer::probe(junk).ok);
    EXPECT(FilePlayer::canRead("x.WAV") && FilePlayer::canRead("x.flac") && FilePlayer::canRead("x.mp3") && !FilePlayer::canRead("x.txt"));

    {
        FilePlayer p;
        PlayerRig rig;
        p.prepare(48000.0);
        p.play();
        EXPECT(!p.playing()); // nothing to play
        // Left, right, mono mix, a second file that loops, a missing file, a damaged one.
        p.setTracks({{a.getFullPathName(), 1, true}, {a.getFullPathName(), 2, true}, {a.getFullPathName(), 0, true},
                     {b.getFullPathName(), 1, true}, {dir.getChildFile("fehlt.wav").getFullPathName(), 0, true}, {junk.getFullPathName(), 0, true}, {}});
        EXPECT(p.anyTrack() && p.info(0).ok && !p.info(4).ok && p.info(4).error.isNotEmpty() && !p.info(5).ok);
        EXPECT(std::abs(p.lengthSeconds() - 10007.0 / 48000.0) < 1e-6);
        p.play();
        const auto x = rig.run(p, 200000, 4); // longer than the ring
        EXPECT(rig.active[0] && rig.active[3] && !rig.active[4] && !rig.active[6]);
        bool ok = true;
        for (int i = skip; i < 200000; ++i) {
            const float va = (float)(i % 10007 + 1) / 20000.0f, vb = (float)(i % 3001 + 1) / 20000.0f;
            ok = ok && near(x[0][(size_t)i], va) && near(x[1][(size_t)i], -va) && near(x[2][(size_t)i], 0.0f) && near(x[3][(size_t)i], vb);
        }
        EXPECT(ok); // every loop to the sample, all files aligned
        EXPECT(p.takeDropouts() == 0);

        // Another file joins while the first keeps playing without a gap.
        const auto at = (juce::int64)std::llround(p.positionSeconds() * 48000.0);
        p.setTracks({{a.getFullPathName(), 1, true}, {b.getFullPathName(), 1, true}});
        const auto y = rig.run(p, 60000, 2);
        ok = true;
        for (int i = 0; i < 60000; ++i) ok = ok && near(y[0][(size_t)i], (float)((at + i) % 10007 + 1) / 20000.0f);
        EXPECT(ok);

        // Stop goes back to the start; the output ends in silence without a step.
        p.stop();
        float last = y[0].back(), biggest = 0.0f;
        for (int k = 0; k < 10; ++k) {
            p.process(rig.ptr.data(), rig.active, PlayerRig::kBlock);
            for (float v : rig.buf[0]) {
                biggest = std::max(biggest, std::abs(v - last));
                last = v;
            }
        }
        EXPECT(last == 0.0f && biggest < 0.6f && p.positionSeconds() == 0.0); // 0.5 = the file's own loop point
        p.play();
        const auto z = rig.run(p, 5000, 1);
        ok = true;
        for (int i = skip; i < 5000; ++i) ok = ok && near(z[0][(size_t)i], (float)(i + 1) / 20000.0f);
        EXPECT(ok);
    }
    {
        // Played once: silence after the end, then the transport rewinds by itself.
        FilePlayer p;
        PlayerRig rig;
        p.prepare(48000.0);
        p.setTracks({{b.getFullPathName(), 1, false}});
        p.play();
        const auto x = rig.run(p, 8000, 1);
        EXPECT(near(x[0][2999], 3000.0f / 20000.0f) && x[0][3001] == 0.0f && x[0][7999] == 0.0f);
        p.maintain();
        EXPECT(!p.playing() && p.positionSeconds() == 0.0);
    }
    for (const double fileRate : {44100.0, 96000.0, 47999.0}) {
        // Other sample rates: a tone stays the same tone, also across the loop point.
        const auto f = writeWav(dir.getChildFile("ton.wav"), 1, fileRate, (int)fileRate, [&](int, int i) { // 1 s = whole periods
            return 0.5f * (float)std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * i / fileRate);
        });
        FilePlayer p;
        PlayerRig rig;
        p.prepare(48000.0);
        p.setTracks({{f.getFullPathName(), 1, true}});
        p.play();
        const auto x = rig.run(p, 120000, 1);
        float worst = 0.0f;
        for (int i = skip; i < 120000; ++i)
            worst = std::max(worst, std::abs(x[0][(size_t)i] - 0.5f * (float)std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * i / 48000.0)));
        EXPECT(p.takeDropouts() == 0);
        EXPECT(worst < 5.0e-4f);
    }
    dir.deleteRecursively();
}

void equaliser() {
    rkui::Scene s;
    s.sources.resize(2);
    rkui::assignSourceIds(s);
    const auto old = juce::JSON::parse(rkui::sceneToJson(s)); // before anyone touched an EQ
    EXPECT(!old.hasProperty("masterEq"));

    rk::EqSettings eq;
    eq.bands[0].on = true;
    eq.bands[3] = {true, rk::EqType::LowPass, 2500.0f, -4.5f, 2.0f};
    s.sources[1].eq = eq;
    s.layout.speakers[2].eq = eq;
    s.masterEq = eq;
    rkui::Scene back;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(s), back));
    EXPECT(back.sources[1].eq == eq && back.sources[0].eq == rk::EqSettings());
    EXPECT(back.layout.speakers[2].eq == eq && back.layout.speakers[1].eq == rk::EqSettings());
    EXPECT(back.masterEq == eq);

    // Changing the radius keeps the correction of the speakers.
    back.radius = 4.0f;
    EXPECT(rkui::regenerateLayout(back) && back.layout.speakers[2].eq == eq);

    // A snapshot recalls the EQ. One from a version without EQ leaves it alone.
    rkui::Snapshot flat = rkui::captureSnapshot(back, {}, "1", 0.0f);
    flat.sources[1].eq = {};
    rkui::Scene out;
    rkui::blendSnapshot(out, back, flat, 1.0f);
    EXPECT(out.sources[1].eq == rk::EqSettings());
    back.snapshots = {flat};
    auto v = juce::JSON::parse(rkui::sceneToJson(back));
    for (auto& x : *v["snapshots"][0]["sources"].getArray()) x.getDynamicObject()->removeProperty("eq");
    rkui::Scene legacy;
    EXPECT(rkui::sceneFromJson(juce::JSON::toString(v), legacy));
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(legacy), legacy)); // still known after saving again
    rkui::blendSnapshot(out, legacy, legacy.snapshots[0], 1.0f);
    EXPECT(out.sources[1].eq == eq);

    // Damaged values.
    v.getDynamicObject()->setProperty("masterEq", juce::JSON::parse(R"([1, null, {"band":0}, {"band":99,"on":true}, {"band":2,"on":true,"type":"x","freqHz":-1e30,"gainDb":1e30,"q":"a"}])"));
    EXPECT(rkui::sceneFromJson(juce::JSON::toString(v), legacy));
    EXPECT(legacy.masterEq.numActive() == 1 && legacy.masterEq.bands[1].freqHz == rk::kEqMinHz && legacy.masterEq.bands[1].gainDb == rk::kEqMaxGainDb);
}

void speakerLists() {
    auto u = [](const char* s) { return juce::String::fromUTF8(s); };
    auto near = [](float a, float b) { return std::abs(a - b) < 2e-3f; };
    rkui::SpeakerList out;
    juce::String error;
    const rk::SpeakerLayout none;

    // There and back, German and English, with everything the table holds.
    auto l = rk::presets::dome({8, 6}, 3.0f, true);
    l.speakers[1].name = "Links; \"hinten\"";
    l.speakers[2].gainDb = -3.5f;
    l.speakers[2].delayMs = 4.25f;
    l.speakers[3].output = 40;
    l.speakers[4].output = rk::Speaker::kOutputNone;
    l.speakers[5].isSubwoofer = true;
    rkui::setAimAngles(l.speakers[6], 45.0f, -20.0f);
    for (bool german : {true, false}) {
        const auto csv = juce::String::charToString(0xfeff) + rkui::speakerListToCsv(l, german);
        EXPECT(rkui::speakerListFromText(csv, none, 3.0f, out, error));
        EXPECT(out.layout.speakers.size() == l.speakers.size() && out.skippedLines == 0 && !out.fromCorner);
        for (size_t i = 0; i < l.speakers.size() && i < out.layout.speakers.size(); ++i) {
            const auto& a = l.speakers[i];
            const auto& b = out.layout.speakers[i];
            EXPECT(a.name == b.name && rk::length(a.position - b.position) < 2e-3f && near(a.gainDb, b.gainDb) && near(a.delayMs, b.delayMs));
            EXPECT(a.output == b.output && a.isSubwoofer == b.isSubwoofer);
            EXPECT(rk::length(a.aimDirection() - b.aimDirection()) < 5e-3f && (rk::length(a.aim) < 1e-6f) == (rk::length(b.aim) < 1e-6f));
        }
    }

    // Units in the headings, columns in any order, a broken and an empty line.
    EXPECT(rkui::speakerListFromText("z [mm]\tx [mm]\ty [mm]\tLabel\n1200\t-1500,5\t2000\tA\n\t\t\t\n0\t?\t1\tB\n0\t1500\t2000\tC\n", none, 3.0f, out, error));
    EXPECT(out.layout.speakers.size() == 2 && out.skippedLines == 1 && near(out.layout.speakers[0].position.x, -1.5005f) && near(out.layout.speakers[0].position.z, 1.2f) && out.layout.speakers[1].name == "C");

    // Angles, with units behind the values and without a distance.
    EXPECT(rkui::speakerListFromText(u("Lautsprecher;Azimut (°);Elevation;Abstand\nL;30°;0;2,5 m\nR;-30;10;\n"), none, 4.0f, out, error));
    EXPECT(out.layout.speakers.size() == 2 && near(rk::toPolar(out.layout.speakers[0].position).azimuthDeg, 30.0f) && near(rk::length(out.layout.speakers[0].position), 2.5f) && near(rk::length(out.layout.speakers[1].position), 4.0f));

    // Without a heading.
    EXPECT(rkui::speakerListFromText("-1.5,2,0\n1.5,2,0\n", none, 3.0f, out, error) && out.layout.speakers.size() == 2 && near(out.layout.speakers[1].position.x, 1.5f));
    EXPECT(rkui::speakerListFromText("1;-1,5;2;0\n2;1,5;2;0\n", none, 3.0f, out, error) && near(out.layout.speakers[0].position.x, -1.5f) && out.layout.speakers[1].name == "2");
    EXPECT(rkui::speakerListFromText("L,-1.5,2\nR,1.5,2\n", none, 3.0f, out, error) && out.layout.speakers[1].name == "R");

    // Counted from a corner of the room.
    EXPECT(rkui::speakerListFromText("x;y\n0;0\n8;0\n8;6\n0;6\n", none, 3.0f, out, error) && out.fromCorner);
    rkui::centreSpeakers(out.layout);
    EXPECT(near(out.layout.speakers[0].position.x, -4.0f) && near(out.layout.speakers[2].position.y, 3.0f));

    // The same number of speakers: what the list does not say stays.
    rk::SpeakerLayout two = rk::presets::stereo();
    two.speakers[1].eq.bands[2].on = true;
    two.speakers[1].gainDb = -2.0f;
    EXPECT(rkui::speakerListFromText("x;y\n-1;1\n1;1\n", two, 3.0f, out, error) && out.layout.speakers[1].eq == two.speakers[1].eq && out.layout.speakers[1].gainDb == -2.0f);
    EXPECT(rkui::speakerListFromText("x;y\n-1;1\n1;1\n0;1\n", two, 3.0f, out, error) && out.layout.speakers[1].eq == rk::EqSettings());

    // IEM layout: imaginary speakers play nothing, radius 1 everywhere means directions only.
    const char* iem = R"({"Name":"x","LoudspeakerLayout":{"Name":"y","Loudspeakers":[
        {"Azimuth":30.0,"Elevation":0.0,"Radius":1.0,"IsImaginary":false,"Channel":2,"Gain":1.0},
        {"Azimuth":-30.0,"Elevation":0.0,"Radius":1.0,"IsImaginary":false,"Channel":1,"Gain":0.5},
        {"Azimuth":0.0,"Elevation":-90.0,"Radius":1.0,"IsImaginary":true,"Channel":-1,"Gain":0.0}]}})";
    EXPECT(rkui::isIemLayout(iem) && rkui::speakerListFromText(iem, none, 4.0f, out, error));
    EXPECT(out.layout.speakers.size() == 2 && out.layout.speakers[0].outputFor(0) == 1 && near(rk::length(out.layout.speakers[0].position), 4.0f) && near(out.layout.speakers[1].gainDb, -6.0206f));

    // Things that are no list, unclear units, too many lines.
    for (const char* bad : {"", "\n\n", "Hallo Welt", "a;b;c\n1;2;3", "Name;Pegel\nA;1", "{\"LoudspeakerLayout\":[]}", "\"LoudspeakerLayout\"", "x;y\n1500;2000\n", "x;y\nnan;inf\n"}) {
        error.clear();
        EXPECT(!rkui::speakerListFromText(bad, none, 3.0f, out, error) && error.isNotEmpty());
    }
    juce::String many = "x;y\n";
    for (int i = 0; i < 200; ++i) many << (i % 10 - 5) << ";" << i / 10 << "\n";
    EXPECT(rkui::speakerListFromText(many, none, 3.0f, out, error) && out.tooMany && (int)out.layout.speakers.size() == rk::kMaxSpeakers);
    juce::Random random(7);
    const juce::String good = rkui::speakerListToCsv(l, true);
    for (int k = 0; k < 3000; ++k) {
        juce::String t = good.substring(0, random.nextInt(good.length()));
        for (int c = 0; c < 8; ++c) {
            const int at = random.nextInt(juce::jmax(1, t.length()));
            t = t.replaceSection(at, random.nextInt(4), juce::String::charToString((juce::juce_wchar)juce::String(";,\t\"\n-e9.(x#\\")[random.nextInt(13)]));
        }
        if (rkui::speakerListFromText(t, two, 3.0f, out, error))
            for (const auto& s : out.layout.speakers) EXPECT(rk::isFinite(s.position) && std::isfinite(s.gainDb) && std::abs(s.position.x) <= 500.0f);
    }

    // The floor plan travels with the project, damaged values are clamped.
    rkui::Scene s;
    s.floorPlan = {"/tmp/Saal.png", 24.5f, 1.0f, -2.0f, 90.0f, 0.4f, true};
    rkui::Scene back;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(s), back) && back.floorPlan == s.floorPlan);
    EXPECT(rkui::sceneFromJson(R"({"format":"raumklang","version":1,"floorPlan":{"file":"a","widthM":-5,"x":1e30,"opacity":"x"}})", back));
    EXPECT(back.floorPlan.widthM == 0.5f && back.floorPlan.x == 500.0f && back.floorPlan.opacity == 0.5f);
}

void snapshotSourceIds() {
    // Three sources with different levels, stored in a snapshot.
    rkui::Scene s;
    for (int i = 0; i < 3; ++i) {
        rkui::SourceInfo x;
        x.name = juce::String::charToString((juce::juce_wchar)('A' + i));
        x.gainDb = -10.0f * (float)(i + 1);
        x.inputChannel = i;
        s.sources.push_back(x);
    }
    rkui::assignSourceIds(s);
    EXPECT(s.sources[0].id > 0 && s.sources[0].id != s.sources[1].id && s.sources[1].id != s.sources[2].id);
    s.snapshots.push_back(rkui::captureSnapshot(s, {}, "1", 0.0f));

    auto recall = [](const rkui::Scene& from) {
        rkui::Scene out;
        rkui::blendSnapshot(out, from, from.snapshots[0], 1.0f);
        return out.sources;
    };
    auto near = [](float a, float b) { return std::abs(a - b) < 1e-4f; };

    // Removing a source leaves the others with their own values.
    rkui::Scene removed = s;
    removed.sources.erase(removed.sources.begin());
    for (auto& x : removed.sources) x.gainDb = 0.0f;
    const auto r = recall(removed);
    EXPECT(r.size() == 2 && near(r[0].gainDb, -20.0f) && r[0].inputChannel == 1 && near(r[1].gainDb, -30.0f) && r[1].inputChannel == 2);

    // A copy in between is unknown to the snapshot and stays as it is.
    rkui::Scene copied = s;
    rkui::SourceInfo copy = copied.sources[0];
    copy.id = 0;
    copy.gainDb = 5.0f;
    copied.sources.insert(copied.sources.begin() + 1, copy);
    rkui::assignSourceIds(copied);
    const auto c = recall(copied);
    EXPECT(c.size() == 4 && near(c[0].gainDb, -10.0f) && near(c[1].gainDb, 5.0f) && near(c[2].gainDb, -20.0f) && near(c[3].gainDb, -30.0f));

    // A new source never takes over the id of a removed one that a snapshot remembers.
    rkui::Scene added = removed;
    added.sources.push_back({});
    rkui::assignSourceIds(added);
    EXPECT(added.sources.back().id != s.sources[0].id);

    // The ids survive the project file.
    rkui::Scene back;
    EXPECT(rkui::sceneFromJson(rkui::sceneToJson(removed), back));
    const auto b = recall(back);
    EXPECT(b.size() == 2 && near(b[0].gainDb, -20.0f) && near(b[1].gainDb, -30.0f));

    // Files without ids list the sources of a snapshot in the order of the project;
    // ids that appear twice are repaired.
    rkui::Scene old, twice;
    EXPECT(rkui::sceneFromJson(R"({"format":"raumklang","sources":[{"gainDb":0},{"gainDb":0}],
        "snapshots":[{"sources":[{"gainDb":-1},{"gainDb":-2}]}]})", old));
    old.sources.erase(old.sources.begin());
    const auto o = recall(old);
    EXPECT(o.size() == 1 && near(o[0].gainDb, -2.0f));
    EXPECT(rkui::sceneFromJson(R"({"format":"raumklang","sources":[{"id":7},{"id":7},{"id":-3}]})", twice));
    EXPECT(twice.sources[0].id == 7 && twice.sources[1].id > 0 && twice.sources[1].id != 7 && twice.sources[2].id > 0);
}

void sofaFiles() {
    // A real SOFA file (MIT KEMAR, from libmysofa's sources): 710 directions at 44.1 kHz.
    const juce::File f(RK_TEST_SOFA);
    EXPECT(f.existsAsFile());
    const auto r = rkui::loadSofa(f);
    EXPECT(r.set != nullptr);
    if (r.set != nullptr) {
        const auto& s = *r.set;
        EXPECT(s.valid());
        EXPECT(s.directions.size() == 710);
        EXPECT(std::abs(s.sampleRate - 44100.0) < 0.5);
        EXPECT(r.summary().contains("710"));
        // Left source: the left ear is louder and earlier.
        const int d = s.nearest(rk::toCartesian({90.0f, 0.0f, 1.0f}));
        double el = 0, er = 0;
        int ol = -1, orr = -1;
        float pl = 0, pr = 0;
        for (int k = 0; k < s.length; ++k) {
            const float a = s.left[(size_t)d * (size_t)s.length + (size_t)k], b = s.right[(size_t)d * (size_t)s.length + (size_t)k];
            el += (double)a * a;
            er += (double)b * b;
            pl = std::max(pl, std::abs(a));
            pr = std::max(pr, std::abs(b));
        }
        for (int k = 0; k < s.length && (ol < 0 || orr < 0); ++k) {
            if (ol < 0 && std::abs(s.left[(size_t)d * (size_t)s.length + (size_t)k]) > 0.3f * pl) ol = k;
            if (orr < 0 && std::abs(s.right[(size_t)d * (size_t)s.length + (size_t)k]) > 0.3f * pr) orr = k;
        }
        EXPECT(el > 4.0 * er);
        EXPECT(ol >= 0 && orr > ol + 10); // about 0.6 ms at 44.1 kHz
    }
    // The second head that ships with the app: Neumann KU 100 of TH Köln, 2702 directions at 48 kHz.
    {
        const auto ku = rkui::loadSofa(juce::File(RK_TEST_SOFA_KU100));
        EXPECT(ku.set != nullptr);
        if (ku.set != nullptr) {
            const auto& s = *ku.set;
            EXPECT(s.valid());
            EXPECT(s.directions.size() == 2702);
            EXPECT(std::abs(s.sampleRate - 48000.0) < 0.5);
            const int d = s.nearest(rk::toCartesian({90.0f, 0.0f, 1.0f}));
            double el = 0, er = 0;
            for (int k = 0; k < s.length; ++k) {
                const float a = s.left[(size_t)d * (size_t)s.length + (size_t)k], b = s.right[(size_t)d * (size_t)s.length + (size_t)k];
                el += (double)a * a;
                er += (double)b * b;
            }
            EXPECT(el > 4.0 * er); // left source: the left ear is louder
        }
    }
    // Garbage, truncated files and a missing file give an error, never a crash.
    EXPECT(rkui::loadSofa(juce::File("/nonexistent/x.sofa")).set == nullptr);
    juce::MemoryBlock data;
    EXPECT(f.loadFileAsData(data));
    juce::Random rnd(7);
    for (int i = 0; i < 40; ++i) {
        juce::MemoryBlock m(data);
        if (i % 2 == 0) m.setSize((size_t)rnd.nextInt((int)juce::jmin<size_t>(m.getSize(), 200000)) + 1);
        else
            for (int k = 0; k < 200; ++k) static_cast<char*>(m.getData())[rnd.nextInt((int)m.getSize())] = (char)rnd.nextInt(256);
        const auto bad = rkui::loadSofa(m.getData(), m.getSize(), "x");
        EXPECT(bad.set == nullptr || bad.set->valid());
    }
    const char junk[] = "not a sofa file at all";
    EXPECT(rkui::loadSofa(junk, sizeof(junk), "x").set == nullptr);
}

void motions() {
    // Files from before the motion list: "orbit" means the circle.
    {
        auto v = juce::JSON::parse(R"({"format":"raumklang","version":1,"sources":[{"orbit":true},{"orbit":false},{"motion":99}]})");
        const auto s = rkui::sceneFromVar(v);
        EXPECT(s.sources.size() == 3);
        EXPECT(s.sources[0].motion == rkui::Motion::Circle);
        EXPECT(s.sources[1].motion == rkui::Motion::Off);
        EXPECT((int)s.sources[2].motion < rkui::kNumMotions);
    }
    const rk::Vec3 anchors[] = {{0.0f, 2.0f, 0.0f}, {-1.5f, -1.0f, 0.8f}, {3.0f, 0.5f, -0.4f}, {0.0f, 0.1f, 0.0f}};
    for (int m = 2; m < rkui::kNumMotions; ++m) {
        const auto kind = static_cast<rkui::Motion>(m);
        for (const auto& a : anchors) {
            // Switching a pattern on never jumps: phase 0 is the anchor.
            EXPECT(rk::length(rkui::motionPosition(kind, a, 0.0) - a) < 1.0e-3f);
            // Smooth and finite all the way, and it really moves.
            rk::Vec3 prev = a;
            float farthest = 0.0f;
            for (int k = 1; k <= 2000; ++k) {
                const double ph = k * 0.01;
                const auto p = rkui::motionPosition(kind, a, ph);
                EXPECT(rk::isFinite(p));
                EXPECT(rk::length(p - prev) < 0.25f);
                farthest = std::max(farthest, rk::length(p - a));
                prev = p;
            }
            if (rk::length(a) > 1.0f) EXPECT(farthest > 0.3f);
        }
    }
    // The eight never passes through the listening spot.
    for (int k = 0; k < 1000; ++k) {
        const auto p = rkui::motionPosition(rkui::Motion::Figure8, {0.0f, 2.5f, 0.0f}, k * 0.00628);
        EXPECT(std::sqrt(p.x * p.x + p.y * p.y) >= 0.64f * 2.5f);
    }
    // A full cycle of the pendulum and the up-and-down returns to the start.
    for (auto kind : {rkui::Motion::Pendulum, rkui::Motion::UpDown}) {
        const rk::Vec3 a{1.0f, 2.0f, 0.3f};
        EXPECT(rk::length(rkui::motionPosition(kind, a, juce::MathConstants<double>::twoPi) - a) < 1.0e-3f);
    }
}

// The recorder: every sample pushed from an "audio thread" must be in the files, in order.
static void recorder() {
    const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("rk-recorder-test-" + juce::String(juce::Random::getSystemRandom().nextInt(1000000)));
    juce::WavAudioFormat wav;
    auto readAll = [&](const juce::File& f, juce::AudioBuffer<float>& into, double& rate) {
        std::unique_ptr<juce::AudioFormatReader> r(wav.createReaderFor(f.createInputStream().release(), true));
        if (r == nullptr) return false;
        rate = r->sampleRate;
        into.setSize((int)r->numChannels, (int)r->lengthInSamples);
        return r->read(&into, 0, (int)r->lengthInSamples, 0, true, true);
    };
    // Sample i of channel c is c + i / 100000: every position is recognisable.
    auto feed = [](rkapp::Recorder& rec, int channels, int total) {
        juce::Random rnd(7);
        std::vector<std::vector<float>> block((size_t)channels);
        std::vector<const float*> ptrs((size_t)channels);
        int done = 0;
        while (done < total) {
            const int n = juce::jmin(total - done, 1 + rnd.nextInt(1500));
            for (int c = 0; c < channels; ++c) {
                block[(size_t)c].resize((size_t)n);
                for (int i = 0; i < n; ++i) block[(size_t)c][(size_t)i] = (float)c + (float)(done + i) / 100000.0f;
                ptrs[(size_t)c] = block[(size_t)c].data();
            }
            rec.push(ptrs.data(), channels, n);
            done += n;
            if (rnd.nextInt(8) == 0) juce::Thread::sleep(2); // like callbacks: the writer keeps up
        }
    };
    {
        // One file with twelve channels, beyond what fits in memory-free "2 or 6 channels" paths.
        rkapp::Recorder rec;
        EXPECT(rec.start(dir, "mehrkanal", 12, 48000.0, false, {}).isEmpty());
        EXPECT(rec.isRecording());
        feed(rec, 12, 60000);
        const auto res = rec.stop();
        EXPECT(!rec.isRecording());
        EXPECT(res.error.isEmpty());
        EXPECT(res.droppedSamples == 0);
        EXPECT(res.files.size() == 1);
        EXPECT(std::abs(res.seconds - 1.25) < 1.0e-9);
        juce::AudioBuffer<float> got;
        double rate = 0.0;
        EXPECT(res.files.size() == 1 && readAll(res.files[0], got, rate));
        EXPECT(rate == 48000.0);
        EXPECT(got.getNumChannels() == 12);
        EXPECT(got.getNumSamples() == 60000);
        bool same = got.getNumChannels() == 12 && got.getNumSamples() == 60000;
        for (int c = 0; same && c < 12; ++c)
            for (int i = 0; same && i < 60000; i += 7) same = got.getSample(c, i) == (float)c + (float)i / 100000.0f;
        EXPECT(same);
    }
    {
        // One mono file per speaker, numbered and named, missing input channels as silence.
        rkapp::Recorder rec;
        EXPECT(rec.start(dir, "einzeln", 3, 44100.0, true, {"1", "Links hinten", "Sub/Woofer"}).isEmpty());
        std::vector<float> a(5000, 0.25f);
        const float* two[2] = {a.data(), nullptr};
        rec.push(two, 2, 5000); // channel 2 is null, channel 3 not delivered at all
        const auto res = rec.stop();
        EXPECT(res.files.size() == 3);
        if (res.files.size() == 3) {
            EXPECT(res.files[0].getFileName() == "einzeln 01.wav");
            EXPECT(res.files[1].getFileName() == "einzeln 02 Links hinten.wav");
            EXPECT(res.files[2].getFileName().startsWith("einzeln 03 Sub"));
            for (int f = 0; f < 3; ++f) {
                juce::AudioBuffer<float> got;
                double rate = 0.0;
                EXPECT(readAll(res.files[f], got, rate));
                EXPECT(got.getNumChannels() == 1 && got.getNumSamples() == 5000);
                if (got.getNumChannels() == 1 && got.getNumSamples() == 5000) EXPECT(got.getSample(0, 4999) == (f == 0 ? 0.25f : 0.0f));
            }
        }
    }
    {
        // More audio than the ring holds, with no time for the writer: blocks are dropped and
        // counted, nothing blocks or overflows, and the file holds whole blocks only.
        rkapp::Recorder rec;
        EXPECT(rec.start(dir, "zu-schnell", 2, 48000.0, false, {}).isEmpty());
        std::vector<float> a(48000, 0.5f);
        const float* two[2] = {a.data(), a.data()};
        for (int i = 0; i < 12; ++i) rec.push(two, 2, 48000); // twelve seconds at once
        const auto res = rec.stop();
        EXPECT(res.droppedSamples > 0);
        EXPECT(res.droppedSamples % 48000 == 0);
        EXPECT(std::abs(res.seconds * 48000.0 + (double)res.droppedSamples - 12.0 * 48000.0) < 0.5);
    }
    {
        // A second take does not overwrite the first, and stopping twice is harmless.
        rkapp::Recorder rec;
        EXPECT(rec.start(dir, "mehrkanal", 2, 48000.0, false, {}).isEmpty());
        const auto res = rec.stop();
        EXPECT(res.files.size() == 1 && res.files[0].getFileName() != "mehrkanal.wav");
        EXPECT(rec.stop().files.isEmpty());
        std::vector<float> a(64, 0.0f);
        const float* one[1] = {a.data()};
        rec.push(one, 1, 64); // not recording: ignored
        EXPECT(!rec.start(juce::File(), "x", 0, 48000.0, false, {}).isEmpty());
    }
    dir.deleteRecursively();
}

/// A mouse event at `pos` for a press at `down` (both in the component's coordinates).
juce::MouseEvent mouse(juce::Component& c, juce::Point<float> pos, juce::Point<float> down, int mods = 0) {
    const auto now = juce::Time::getCurrentTime();
    return {juce::Desktop::getInstance().getMainMouseSource(), pos, juce::ModifierKeys(mods | juce::ModifierKeys::leftButtonModifier),
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &c, &c, now, down, now, 1, pos != down};
}

void controls() {
    const int shift = juce::ModifierKeys::shiftModifier;
    {
        // The wheel scrolls the page and leaves the value alone; with Cmd or Ctrl it changes it.
        rkui::ParamSlider s("Pegel", -60, 12, 0.1, "dB", 1, 0);
        s.setSize(320, 38);
        int commits = 0;
        s.onCommit = [&] { ++commits; };
        juce::MouseWheelDetails w{};
        w.deltaY = 0.5f;
        auto& sl = s.slider();
        const juce::Point<float> p{50.0f, 19.0f};
        const auto now = juce::Time::getCurrentTime();
        auto wheel = [&](int mods) {
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys(mods), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                    &sl, &sl, now, p, now, 1, false);
        };
        // Not compared with 0: on arm64 the slider's rounding to its step leaves 3e-15 there.
        const double before = s.getValue();
        sl.mouseWheelMove(wheel(0), w);
        EXPECT(s.getValue() == before && commits == 0);
        sl.mouseWheelMove(wheel(juce::ModifierKeys::commandModifier), w);
        EXPECT(std::abs(s.getValue() - before) >= 0.05 && commits == 1);
    }
    {
        // Shift: a tenth of the way for the same mouse movement.
        auto moved = [&](int mods) {
            rkui::ParamSlider s("Pegel", 0, 100, 0.01, "%", 2, 0);
            s.setSize(400, 38);
            auto& sl = s.slider();
            const juce::Point<float> a{(float)sl.getWidth() * 0.5f, 19.0f};
            sl.mouseDown(mouse(sl, a, a, mods));
            const double before = s.getValue();
            sl.mouseDrag(mouse(sl, a.translated(40.0f, 0.0f), a, mods));
            const double after = s.getValue();
            sl.mouseUp(mouse(sl, a.translated(40.0f, 0.0f), a, mods));
            return after - before;
        };
        const double coarse = moved(0), fine = moved(shift);
        EXPECT(coarse > 5.0);
        EXPECT(std::abs(fine * 10.0 - coarse) < 0.5);
    }
    {
        // Master: a click anywhere on the track does not move it, dragging moves it by the distance.
        rkui::OutputStrip m;
        m.setSize(240, 64);
        m.setGainDb(-30.0f);
        int changes = 0;
        float db = -30.0f;
        int commits = 0;
        m.onChange = [&](float v) { ++changes; db = v; };
        m.onCommit = [&] { ++commits; };
        const juce::Point<float> right{220.0f, 38.0f};
        m.mouseDown(mouse(m, right, right));
        m.mouseUp(mouse(m, right, right));
        EXPECT(changes == 0 && commits == 0);
        m.mouseDown(mouse(m, right, right));
        m.mouseDrag(mouse(m, right.translated(-20.8f, 0.0f), right)); // a tenth of 208 px: 7.2 dB
        EXPECT(std::abs(db + 37.0f) < 0.51f);
    }
    {
        // View: a click (also one that slips by a pixel) selects and moves nothing, the nearest
        // source wins, and a dragged source keeps its distance to the mouse.
        rkui::Scene s;
        s.presetId = "ring";
        rkui::regenerateLayout(s);
        for (float x : {0.0f, 0.2f}) {
            rkui::SourceInfo src;
            src.position = {x, 1.0f, 0.0f};
            s.sources.push_back(src);
        }
        rkui::StageView v;
        v.setSize(700, 700);
        v.setScene(s);
        int selected = -1, moves = 0, ends = 0;
        rk::Vec3 last{};
        v.onSourceSelected = [&](int i) { selected = i; };
        v.onSourceMoved = [&](int, rk::Vec3 q) { ++moves; last = q; };
        v.onDragEnd = [&] { ++ends; };
        const auto a = v.toScreen(s.sources[0].position).translated(-6.0f, 0.0f);
        v.mouseDown(mouse(v, a, a));
        v.mouseDrag(mouse(v, a.translated(1.0f, 0.0f), a));
        v.mouseUp(mouse(v, a.translated(1.0f, 0.0f), a));
        EXPECT(selected == 0 && moves == 0 && ends == 0);
        v.mouseDown(mouse(v, a, a));
        v.mouseDrag(mouse(v, a.translated(0.0f, -50.0f), a));
        v.mouseUp(mouse(v, a.translated(0.0f, -50.0f), a));
        EXPECT(moves == 1 && ends == 1);
        EXPECT(std::abs(last.x) < 0.01f && last.y > 1.1f);
    }
    {
        // A folded section hides its rows and nothing else, and remembers that it is open.
        rkui::FormPage page;
        page.setSize(320, 600);
        page.addSection("Limiter", "Info", "test-section", [] { return juce::String("Aus"); });
        auto* inside = page.add(std::make_unique<rkui::ParamSlider>("Ceiling", -20, 0, 0.1, "dBFS", 1, 0), 32);
        page.add(std::make_unique<rkui::SectionHeader>("Danach"), 26);
        auto* after = page.add(std::make_unique<rkui::ParamSlider>("Pegel", -20, 0, 0.1, "dB", 1, 0), 32);
        EXPECT(!inside->isVisible() && after->isVisible());
        const int closedY = after->getY();
        auto* header = dynamic_cast<rkui::SectionHeader*>(inside->getParentComponent()->getChildComponent(0));
        EXPECT(header != nullptr && header->keyPressed(juce::KeyPress(juce::KeyPress::returnKey)));
        EXPECT(inside->isVisible() && inside->getHeight() > 0 && after->getY() > closedY);
        EXPECT(rkui::sectionStates().contains("test-section=1"));
    }
    {
        // Keyboard: arrow keys change a segmented control and stop at its ends.
        rkui::Segmented seg({"A", "B"}, false);
        int chosen = -1;
        seg.onChange = [&](int i) { chosen = i; };
        EXPECT(seg.keyPressed(juce::KeyPress(juce::KeyPress::rightKey)) && chosen == 1);
        chosen = -1;
        EXPECT(seg.keyPressed(juce::KeyPress(juce::KeyPress::rightKey)) && chosen == -1);
        EXPECT(!seg.keyPressed(juce::KeyPress('x')));
    }
    {
        // Secondary text stays readable: at least 4.5:1 on every surface, in both themes.
        auto lum = [](juce::Colour c) {
            auto f = [](float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
            return 0.2126f * f(c.getFloatRed()) + 0.7152f * f(c.getFloatGreen()) + 0.0722f * f(c.getFloatBlue());
        };
        for (bool dark : {true, false}) {
            rkui::setDarkMode(dark);
            const auto& p = rkui::palette();
            for (auto bg : {p.bg, p.side, p.bar, p.stage})
                for (auto fg : {p.text2, p.text3}) {
                    const float l1 = lum(bg.overlaidWith(fg)), l2 = lum(bg);
                    EXPECT((std::max(l1, l2) + 0.05f) / (std::min(l1, l2) + 0.05f) >= 4.5f);
                }
        }
        rkui::setDarkMode(true);
    }
}

int main() {
    juce::ScopedJuceInitialiser_GUI init;
    recorder();
    roundTrip();
    rejectsGarbage();
    clampsHostileValues();
    fuzzJson();
    presetsAndAlign();
    atomicWrite();
    translations();
    speakerAngles();
    visuals();
    surveys();
    snapshots();
    snapshotSourceIds();
    equaliser();
    speakerLists();
    filePlayer();
    sofaFiles();
    motions();
    controls();
    std::printf("%s (%d failures)\n", failures == 0 ? "ALL SHARED TESTS PASSED" : "SHARED TESTS FAILED", failures);
    return failures == 0 ? 0 : 1;
}
