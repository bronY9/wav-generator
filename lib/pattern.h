#pragma once
#include <string>
#include <vector>

struct Note {
    bool is_call = false;
    int start = 0;

    std::string instrument;
    std::string pitch;
    int duration = 0;
    int velocity = 0;

    std::string pattern;
};

struct Pattern {
    std::string name;
    int resolution = 0;
    std::vector<Note> notes;
};
