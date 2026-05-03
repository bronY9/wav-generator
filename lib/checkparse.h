#pragma once
#include "fileparser.h"
#include <string>

static int FindInstrumentIndex(const Track& track, const std::string& name) {
    for (int i = 0; i < track.instruments.size(); i++){
        if (track.instruments[i].name == name){
            return i;
        }
    }   
    return -1;
}

static int FindPatternIndex(const Track& track, const std::string& name) {
    for (int i = 0; i < track.patterns.size(); i++){
        if (track.patterns[i].name == name){
            return i;
        }
    }   
    return -1;
}

static Error ValidateTrack(const Track& track) {
    if (track.bpm <= 0){
        return Error::kWrongFileStruct;
    }
    for (int p_i = 0; p_i < track.patterns.size(); p_i++) {
        const Pattern& p = track.patterns[p_i];

        if (p.resolution <= 0){
            return Error::kWrongFileStruct;
        }
        for (const Note& note : p.notes) {
            if (note.start < 0){
                return Error::kWrongPatternParameters;
            }
            if (note.is_call) {
                if (note.pattern.empty()){
                    return Error::kWrongPatternParameters;
                }
                if (FindPatternIndex(track, note.pattern) == -1){
                    return Error::kWrongPatternParameters;
                }
            } else {
                if (FindInstrumentIndex(track, note.instrument) == -1){
                    return Error::kWrongPatternParameters;
                }
                if (note.duration < 0 || note.pitch.empty()){
                    return Error::kWrongPatternParameters;
                }
                if (note.velocity < 0 || note.velocity > 100){
                    return Error::kWrongPatternParameters;
                }
            }
        }
    }

    return Error::kOk;
}
