// Raumklang UI: speaker lists as a table (CSV, e.g. from Excel or a CAD program) and layouts
// from the IEM plug-ins (JSON with "LoudspeakerLayout").
//
// Table: one speaker per line. Columns are found by their names (German or English): name, x, y, z
// or azimuth, elevation, distance, then level, delay, output, subwoofer, rotation, tilt. Units in
// the heading count, e.g. "x (mm)"; without one it is metres and degrees. Without a heading:
// [number or name,] x, y[, z]. Semicolon, comma and tab all separate, also with decimal commas.
// Coordinates as everywhere in Raumklang: origin = listener's ears, x right, y front, z up,
// azimuth positive to the left.
#pragma once

#include <juce_core/juce_core.h>
#include <rk/layout.hpp>

namespace rkui {

struct SpeakerList {
    rk::SpeakerLayout layout;
    int skippedLines = 0;      // lines without a usable position
    bool tooMany = false;      // more than rk::kMaxSpeakers, the rest is missing
    /// All speakers lie to the right of and in front of the origin: the list seems to count
    /// from a corner of the room, not from the listener.
    bool fromCorner = false;
};

/// True for text that is an IEM layout (such files share the ending .json with others).
bool isIemLayout(const juce::String& text);

/// Reads a table or an IEM layout. With as many speakers as `current`, everything the list does
/// not mention (EQ, level, delay, output, direction) stays with the speaker of the same number.
/// `defaultRadius` is used where the list has directions only. Returns false and a short German
/// message (translate with tr()) on failure.
bool speakerListFromText(const juce::String& text, const rk::SpeakerLayout& current, float defaultRadius, SpeakerList& out, juce::String& error);

/// Moves the speakers so that the origin is in the middle of them (seen from above).
void centreSpeakers(rk::SpeakerLayout& l);

/// The table for Excel and similar: `german` picks German headings, semicolons and decimal commas.
juce::String speakerListToCsv(const rk::SpeakerLayout& l, bool german);

} // namespace rkui
