#pragma once
#include "checkparse.h"
#include <vector>
#include <string>

struct Event {
    int start = 0;
    int duration = 0;
    int velocity = 0;
    std::string instrument;
    std::string pitch;
};

static int UnitsToSamplesInt(int units, int bpm, int resolution, int sample_rate) {
    long long num = units * 60 * (long long)sample_rate;
    long long den = bpm * (long long)resolution;
    long long v = (num + den / 2) / den;
    return (int)v;
}

static Error PatternByIndex(const Track& track, int pat_idx, int base_sample, int sample_rate,
        std::vector<Event>& out_events) {
    if (pat_idx < 0 || pat_idx >= track.patterns.size())
        return Error::kWrongPatternParameters;

    const Pattern& p = track.patterns[pat_idx];

    for (const Note& note : p.notes) {
        int start_offset = UnitsToSamplesInt(note.start, track.bpm, p.resolution, sample_rate);
        int abs_start = base_sample + start_offset;

        if (note.is_call) {
            int called_idx = FindPatternIndex(track, note.pattern);
            if (called_idx == -1) {
                return Error::kWrongPatternParameters;
            }
            Error e = PatternByIndex(track, called_idx, abs_start, sample_rate, out_events);
            if (e != Error::kOk) {
                return e;
            }
        } else {
            int dur = UnitsToSamplesInt(note.duration, track.bpm, p.resolution, sample_rate);
            Event ev;
            ev.start = abs_start;
            ev.duration = dur;
            ev.velocity = note.velocity;
            ev.instrument = note.instrument;
            ev.pitch = note.pitch;

            out_events.push_back(ev);
        }
    }

    return Error::kOk;
}

static Error ExpandMain(const Track& track, int sample_rate, std::vector<Event>& out_events) {
    out_events.clear();
    Error v = ValidateTrack(track);
    if (v != Error::kOk) {
        return v;
    }
    int main_idx = FindPatternIndex(track, "main");
    if (main_idx == -1) {
        return Error::kWrongPatternParameters;
    }
    int start_time = 0;
    return PatternByIndex(track, main_idx, start_time, sample_rate, out_events);
}
