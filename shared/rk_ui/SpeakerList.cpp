#include "SpeakerList.h"

#include "Pages.h" // aimAngles, setAimAngles

#include <array>
#include <cmath>
#include <optional>

namespace rkui {
namespace {

enum Column { Number, Name, X, Y, Z, Azimuth, Elevation, Distance, Level, Delay, Output, Sub, Rotation, Tilt, kNumColumns };

juce::String u(const char* s) { return juce::String::fromUTF8(s); }

/// Lower case, without the unit in brackets, spaces and signs.
juce::String plainHeading(const juce::String& heading) {
    juce::String t = heading.toLowerCase();
    t = t.upToFirstOccurrenceOf("(", false, false).upToFirstOccurrenceOf("[", false, false);
    return t.retainCharacters(u("abcdefghijklmnopqrstuvwxyzäöüß#"));
}

int columnFor(const juce::String& heading) {
    const juce::String t = plainHeading(heading);
    const std::pair<Column, juce::StringArray> names[] = {
        {Number, {"nummer", "nr", "number", "no", "num", "id", "index", "#"}},
        {Name, {"name", "label", "bezeichnung", "lautsprecher", "speaker", "loudspeaker"}},
        {X, {"x", "posx", "xpos"}},
        {Y, {"y", "posy", "ypos"}},
        {Z, {"z", "posz", "zpos", u("höhe"), "hoehe", "height"}},
        {Azimuth, {"azimut", "azimuth", "azi", "az"}},
        {Elevation, {"elevation", "elev", "ele", "el"}},
        {Distance, {"abstand", "distanz", "entfernung", "radius", "distance", "dist", "r"}},
        {Level, {"pegel", "gain", "level", "trim"}},
        {Delay, {u("verzögerung"), "verzoegerung", "delay", "laufzeit"}},
        {Output, {"ausgang", "output", "out", "kanal", "channel", "ch"}},
        {Sub, {"subwoofer", "sub", "lfe"}},
        {Rotation, {"drehung", "rotation"}},
        {Tilt, {"neigung", "tilt"}},
    };
    for (const auto& [column, list] : names)
        if (list.contains(t)) return column;
    return -1;
}

/// The unit in the heading of a length column, as a factor to metres. 0 = none given.
double lengthUnit(const juce::String& heading) {
    const juce::String t = heading.toLowerCase().fromFirstOccurrenceOf(heading.containsChar('[') ? "[" : "(", false, false).retainCharacters("abcdefghijklmnopqrstuvwxyz\"");
    if (t == "mm") return 0.001;
    if (t == "cm") return 0.01;
    if (t == "m" || t == "meter" || t == "metre" || t == "metres") return 1.0;
    if (t == "ft" || t == "feet") return 0.3048;
    if (t == "in" || t == "inch" || t == "\"") return 0.0254;
    return 0.0;
}

/// A number, with a unit behind it if need be ("2,5 m"). Empty for anything else.
std::optional<double> parseNumber(const juce::String& field, bool decimalComma) {
    juce::String t = field.trim().replace(u("\xe2\x88\x92"), "-");
    if (decimalComma) t = t.replaceCharacter(',', '.');
    int n = 0;
    while (n < t.length() && juce::String("+-0123456789.eE").containsChar(t[n])) {
        // An 'e' only belongs to the number in front of an exponent, not to a word.
        if ((t[n] == 'e' || t[n] == 'E') && !(n > 0 && n + 1 < t.length() && juce::String("+-0123456789").containsChar(t[n + 1]))) break;
        ++n;
    }
    const juce::String number = t.substring(0, n), rest = t.substring(n).trim();
    if (!number.containsAnyOf("0123456789") || rest.containsAnyOf("0123456789.,") || rest.length() > 5) return {};
    if (number.lastIndexOfAnyOf("+-") > 0 && !juce::String("eE").containsChar(number[number.lastIndexOfAnyOf("+-") - 1])) return {};
    if (number.indexOfChar('.') != number.lastIndexOfChar('.')) return {};
    const double v = number.getDoubleValue();
    if (!std::isfinite(v)) return {};
    return v;
}

juce::StringArray splitLine(const juce::String& line, juce::juce_wchar separator) {
    juce::StringArray fields;
    juce::String field;
    bool quoted = false;
    for (int i = 0; i < line.length(); ++i) {
        const auto c = line[i];
        if (c == '"') {
            if (quoted && line[i + 1] == '"') { field << '"'; ++i; }
            else quoted = !quoted;
        } else if (c == separator && !quoted) {
            fields.add(field.trim());
            field.clear();
        } else {
            field << juce::String::charToString(c);
        }
    }
    fields.add(field.trim());
    return fields;
}

bool isYes(const juce::String& f) {
    return juce::StringArray{"1", "ja", "yes", "true", "wahr", "x", "sub", "lfe"}.contains(f.trim().toLowerCase());
}

struct Row {
    juce::String name;
    rk::Vec3 position;
    std::optional<double> level, delay, output, rotation, tilt; // output: 1-based, 0 = none
    std::optional<bool> sub;
    bool aimColumns = false; // the list says where speakers point; empty = towards the listener
};

/// Turns the rows into a layout, keeping what the list does not say (see speakerListFromText).
void finish(const std::vector<Row>& rows, const rk::SpeakerLayout& current, SpeakerList& out) {
    out.layout = {};
    out.layout.name = current.name;
    out.layout.groups = current.groups;
    const bool same = rows.size() == current.speakers.size();
    bool right = true, front = true;
    for (size_t i = 0; i < rows.size(); ++i) {
        const Row& r = rows[i];
        rk::Speaker sp;
        if (same) {
            sp = current.speakers[i];
            sp.mute = sp.solo = false;
        }
        sp.name = (r.name.isNotEmpty() ? r.name.substring(0, 64) : juce::String((int)i + 1)).toStdString();
        sp.position = r.position;
        if (r.level) sp.gainDb = (float)*r.level;
        if (r.delay) sp.delayMs = (float)*r.delay;
        if (r.sub) sp.isSubwoofer = *r.sub;
        if (r.output) {
            const int o = juce::jlimit(0, rk::kMaxSpeakers, juce::roundToInt(juce::jlimit(0.0, 1.0e6, *r.output)));
            sp.output = o == 0 ? rk::Speaker::kOutputNone : (o == (int)i + 1 ? rk::Speaker::kOutputAuto : o - 1);
        }
        if (r.rotation || r.tilt) {
            const float rot = (float)std::remainder(r.rotation.value_or(0.0), 360.0), tilt = (float)juce::jlimit(-90.0, 90.0, r.tilt.value_or(0.0));
            setAimAngles(sp, rot, tilt);
        } else if (r.aimColumns) {
            sp.aim = {};
        }
        right = right && r.position.x >= 0.0f;
        front = front && r.position.y >= 0.0f;
        out.layout.speakers.push_back(sp);
    }
    out.fromCorner = rows.size() >= 3 && right && front;
    rk::sanitize(out.layout);
}

bool readIem(const juce::var& json, const rk::SpeakerLayout& current, float defaultRadius, SpeakerList& out, juce::String& error) {
    struct Entry { Row row; rk::Polar polar; };
    std::vector<Entry> list;
    bool unit = true; // all on the unit sphere: only directions, no real distances
    auto number = [](const juce::var& o, const char* key) -> std::optional<double> {
        const juce::var v = o.getProperty(key, juce::var());
        if (!(v.isDouble() || v.isInt() || v.isInt64())) return {};
        const double d = v;
        return std::isfinite(d) ? std::optional<double>(d) : std::nullopt;
    };
    const juce::var layout = json.getProperty("LoudspeakerLayout", juce::var());
    if (const auto* a = layout.getProperty("Loudspeakers", juce::var()).getArray())
        for (const auto& e : *a) {
            if ((bool)e.getProperty("IsImaginary", false)) continue; // only helps the decoder, plays nothing
            const auto az = number(e, "Azimuth"), el = number(e, "Elevation"), radius = number(e, "Radius");
            if (!az) { ++out.skippedLines; continue; }
            if ((int)list.size() >= rk::kMaxSpeakers) { out.tooMany = true; break; }
            Entry x;
            x.polar = {(float)std::remainder(*az, 360.0), (float)juce::jlimit(-90.0, 90.0, el.value_or(0.0)), (float)juce::jlimit(0.0, 500.0, radius.value_or(1.0))};
            unit = unit && std::abs(x.polar.distance - 1.0f) < 1.0e-3f;
            x.row.output = number(e, "Channel");
            if (const auto g = number(e, "Gain"); g && *g > 0.0) x.row.level = 20.0 * std::log10(*g);
            list.push_back(x);
        }
    if (list.empty()) {
        error = u("Die Datei enthält keine Lautsprecher.");
        return false;
    }
    std::vector<Row> rows;
    for (auto& x : list) {
        if (unit) x.polar.distance = defaultRadius;
        x.row.position = rk::toCartesian(x.polar);
        rows.push_back(x.row);
    }
    finish(rows, current, out);
    out.fromCorner = false; // angles always count from the listener
    return true;
}

} // namespace

bool isIemLayout(const juce::String& text) { return text.contains("\"LoudspeakerLayout\""); }

bool speakerListFromText(const juce::String& text, const rk::SpeakerLayout& current, float defaultRadius, SpeakerList& out, juce::String& error) {
    out = {};
    if (isIemLayout(text)) return readIem(juce::JSON::parse(text), current, defaultRadius, out, error);

    juce::StringArray lines;
    for (auto l : juce::StringArray::fromLines(text)) {
        l = l.trimCharactersAtStart(juce::String::charToString(0xfeff));
        const auto t = l.trim();
        if (t.isEmpty() || t.startsWithIgnoreCase("sep=") || (t.startsWithChar('#') && !t.startsWithIgnoreCase("#;") && !t.startsWithIgnoreCase("#,") && !t.startsWithIgnoreCase("#\t"))) continue;
        if (t.removeCharacters(";,\t \"").isEmpty()) continue; // empty rows from a spreadsheet
        lines.add(l);
        if (lines.size() > 10000) break;
    }
    if (lines.isEmpty()) {
        error = u("Die Datei enthält keine Lautsprecher.");
        return false;
    }
    const juce::String& first = lines[0];
    const juce::juce_wchar separator = first.containsChar('\t') ? '\t' : (first.containsChar(';') ? ';' : ',');
    const bool comma = separator != ',';

    std::array<int, kNumColumns> at;
    at.fill(-1);
    std::array<double, kNumColumns> unit{};
    int start = 0, known = 0;
    {
        const auto heads = splitLine(first, separator);
        for (int i = 0; i < heads.size(); ++i) {
            const int c = columnFor(heads[i]);
            if (c < 0 || at[(size_t)c] >= 0) continue;
            at[(size_t)c] = i;
            unit[(size_t)c] = lengthUnit(heads[i]);
            ++known;
        }
    }
    if (known >= 2) {
        start = 1;
    } else {
        // No heading: [number or name,] x, y[, z].
        at.fill(-1);
        unit.fill(0.0);
        const auto f = splitLine(first, separator);
        int numbers = 0;
        for (const auto& x : f) numbers += parseNumber(x, comma) ? 1 : 0;
        int c = 0;
        if (f.size() >= 3 && !parseNumber(f[0], comma)) at[Name] = c++;
        else if (f.size() >= 4 && numbers >= 4 && parseNumber(f[0], comma) == 1.0) at[Number] = c++;
        if (f.size() - c < 2 || !parseNumber(f[c], comma) || !parseNumber(f[c + 1], comma)) {
            error = u("Spalten nicht erkannt. Die erste Zeile braucht Überschriften, zum Beispiel Name; x; y; z.");
            return false;
        }
        at[X] = c;
        at[Y] = c + 1;
        if (f.size() > c + 2) at[Z] = c + 2;
    }
    const bool cartesian = at[X] >= 0 && at[Y] >= 0;
    if (!cartesian && at[Azimuth] < 0) {
        error = u("In der Liste fehlen Positionen: entweder x und y oder der Azimut.");
        return false;
    }

    std::vector<Row> rows;
    double farthest = 0.0;
    bool unitGiven = false;
    for (int l = start; l < lines.size(); ++l) {
        const auto f = splitLine(lines[l], separator);
        auto text_ = [&](Column c) { return at[(size_t)c] >= 0 && at[(size_t)c] < f.size() ? f[at[(size_t)c]] : juce::String(); };
        auto value = [&](Column c) { return parseNumber(text_(c), comma); };
        auto metres = [&](Column c) -> std::optional<double> {
            const auto v = value(c);
            if (!v) return {};
            farthest = std::max(farthest, std::abs(*v));
            if (unit[(size_t)c] > 0.0) unitGiven = true;
            return *v * (unit[(size_t)c] > 0.0 ? unit[(size_t)c] : 1.0);
        };
        Row r;
        if (cartesian) {
            const auto x = metres(X), y = metres(Y), z = metres(Z);
            if (!x || !y || (!z && text_(Z).isNotEmpty())) { ++out.skippedLines; continue; }
            r.position = {(float)*x, (float)*y, (float)z.value_or(0.0)};
        } else {
            const auto az = value(Azimuth), el = value(Elevation), d = metres(Distance);
            if (!az) { ++out.skippedLines; continue; }
            r.position = rk::toCartesian({(float)std::remainder(*az, 360.0), (float)juce::jlimit(-90.0, 90.0, el.value_or(0.0)), (float)d.value_or(defaultRadius)});
        }
        if (!rk::isFinite(r.position)) { ++out.skippedLines; continue; }
        if ((int)rows.size() >= rk::kMaxSpeakers) { out.tooMany = true; break; }
        r.name = text_(Name).isNotEmpty() ? text_(Name) : text_(Number);
        r.level = value(Level);
        r.delay = value(Delay);
        r.rotation = value(Rotation);
        r.tilt = value(Tilt);
        r.aimColumns = at[Rotation] >= 0 || at[Tilt] >= 0;
        if (at[Sub] >= 0) r.sub = isYes(text_(Sub));
        if (const auto o = text_(Output); o.isNotEmpty())
            r.output = value(Output) ? value(Output) : (o == "-" || o.equalsIgnoreCase("kein") || o.equalsIgnoreCase("none") ? std::optional<double>(0.0) : std::nullopt);
        rows.push_back(r);
    }
    if (rows.empty()) {
        error = u("Die Datei enthält keine Lautsprecher.");
        return false;
    }
    if (!unitGiven && farthest > 100.0) {
        error = u("Die Einheit ist unklar, Werte über 100 m. Bitte die Einheit in die Überschrift schreiben, zum Beispiel x (mm).");
        return false;
    }
    finish(rows, current, out);
    if (!cartesian) out.fromCorner = false;
    return true;
}

void centreSpeakers(rk::SpeakerLayout& l) {
    if (l.speakers.empty()) return;
    rk::Vec3 lo = l.speakers[0].position, hi = lo;
    for (const auto& s : l.speakers) {
        lo.x = std::min(lo.x, s.position.x);
        lo.y = std::min(lo.y, s.position.y);
        hi.x = std::max(hi.x, s.position.x);
        hi.y = std::max(hi.y, s.position.y);
    }
    for (auto& s : l.speakers) {
        s.position.x -= 0.5f * (lo.x + hi.x);
        s.position.y -= 0.5f * (lo.y + hi.y);
    }
}

juce::String speakerListToCsv(const rk::SpeakerLayout& l, bool german) {
    const juce::String sep = german ? ";" : ",";
    auto number = [german](double v, int decimals) {
        juce::String t(v, decimals);
        if (t.containsChar('.')) t = t.trimCharactersAtEnd("0").trimCharactersAtEnd(".");
        if (t == "-0") t = "0";
        return german ? t.replaceCharacter('.', ',') : t;
    };
    auto quoted = [&sep](const juce::String& t) {
        return t.containsAnyOf(sep + "\"\n\r") ? "\"" + t.replace("\"", "\"\"") + "\"" : t;
    };
    juce::String s = german ? u("Nummer;Name;x (m);y (m);z (m);Drehung (°);Neigung (°);Pegel (dB);Verzögerung (ms);Ausgang;Subwoofer")
                            : u("Number,Name,x (m),y (m),z (m),Rotation (°),Tilt (°),Level (dB),Delay (ms),Output,Subwoofer");
    s << "\r\n";
    for (int i = 0; i < (int)l.speakers.size(); ++i) {
        const auto& sp = l.speakers[(size_t)i];
        const auto aim = aimAngles(sp);
        const bool toCentre = rk::length(sp.aim) < 1e-6f; // stays that way when it is moved
        const int out = sp.outputFor(i);
        const juce::StringArray f{juce::String(i + 1), quoted(juce::String::fromUTF8(sp.name.c_str())),
                                  number(sp.position.x, 3), number(sp.position.y, 3), number(sp.position.z, 3),
                                  toCentre ? juce::String() : number(aim.first, 1), toCentre ? juce::String() : number(aim.second, 1), number(sp.gainDb, 1), number(sp.delayMs, 2),
                                  out < 0 ? juce::String("-") : juce::String(out + 1),
                                  sp.isSubwoofer ? juce::String(german ? "ja" : "yes") : juce::String(german ? "nein" : "no")};
        s << f.joinIntoString(sep) << "\r\n";
    }
    return s;
}

} // namespace rkui
