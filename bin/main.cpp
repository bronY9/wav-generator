#include "../lib/fileparser.h"
#include "../lib/checkparse.h"
#include "../lib/combine_pattern.h"
#include "../lib/wav_file.h"
#include "../lib/notes_table.h"
#include "../lib/render.h"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cout << "wrong call format\n";
        return 1;
    }

    std::string in_path = argv[1];
    std::string out_path = argv[2];

    Parser p;
    ParseResult r = p.ParsePath(in_path);

    if (r.type_error != Error::kOk) {
        std::cout << "parse error\n";
        return 1;
    }

    NoteTable notes;

    FileParse("notes.txt", notes);

    Error v = ValidateTrack(r.track);
    if (v != Error::kOk) {
        std::cout << "validate error\n";
        return 1;
    }

    std::vector<Event> events;
    Error e = ExpandMain(r.track, 44100, events);
    if (e != Error::kOk) {
        std::cout << "expand error\n";
        return 1;
    }

    std::vector<float> master;
    Error rr = Renderer::Render(r.track, notes, events, master);
    if (rr != Error::kOk) {
        std::cout << "render error\n";
        return 1;
    }

    WavError w = WavFile::WriteWav(out_path, master);
    if (w != WavError::kOk) {
        std::cout << "wav write error\n";
        return 1;
    }

    return 0;
}
