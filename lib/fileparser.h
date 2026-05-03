#pragma once

#include "instrument.h"
#include "pattern.h"

#include <cctype>
#include <fstream>
#include <string>
#include <vector>

struct Track {
    int bpm = -1;
    std::vector<Instrument> instruments;
    std::vector<Pattern> patterns;
};

enum class Error {
    kOk,
    kReadProblem,
    kWrongFileStruct,
    kWrongInstrumentParameters,
    kWrongPatternParameters,
    kWrongParametersType
};

struct ParseResult{
    Error type_error;
    Track track;
};

class Parser {
private:

    static std::string SkipComment(const std::string& s) {
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '#') {
                if (i == 0) {
                    return "";
                }
                if (std::isspace(s[i - 1])) {
                    return s.substr(0, i);
                }
            }
        }
        return s;
    }

    static std::vector<std::string> Split(const std::string& s) {
        std::vector<std::string> words;
        int i = 0, n = (int)s.size();
        std::string word;
        while (i < n) {
            while (i < n && !std::isspace(s[i])) {
                word += s[i];
                i++;
            }
            if (word.size()) {
                words.push_back(word);
                word.clear();
            }
            i++;
        }
        return words;
    }

    static void CheckStatus(ParseResult& res, bool &inst, bool &pat){
        if (inst || pat) {
            res.type_error = Error::kWrongFileStruct;
        }
    }

    static int ToInt(std::string s) {
        int v = std::stoi(s);
        return v;
    }

    static float ToFloat(const std::string& s) {
        float v = std::stof(s);
        return v;
    }

    static bool SplitKeyValue(const std::string& param, std::string& key, std::string& value) {
        const size_t eq = param.find('=');
        if (eq == std::string::npos) {
            return false;
        }
        if (eq == 0 || eq + 1 >= param.size()) {
            return false;
        }
        key = param.substr(0, eq);
        value = param.substr(eq + 1);
        return true;
    }


    static Error StrInstrument(std::vector<std::string> &words, Instrument &cur) {
        if (words[0] == "effect") {
            if (words.size() < 2) {
                return Error::kWrongInstrumentParameters;
            }
            Effect eff;
            eff.type = words[1];

            for (size_t i = 2; i < words.size(); ++i) {
                std::string key, value;

                if (!SplitKeyValue(words[i], key, value)) {
                    return Error::kWrongInstrumentParameters;
                }
                eff.params.push_back(Parameter{key, value});
            }

            cur.effects.push_back(eff);
            return Error::kOk;
        }
        for (int i = 0; i < words.size(); i++) {
            std::string key, value;
            if (!SplitKeyValue(words[i], key, value)){
                return Error::kWrongInstrumentParameters;
            }
            cur.params.push_back(Parameter{key, value});
        }
        return Error::kOk;
    }

    static Error StrPattern(std::vector<std::string> &words, Pattern &cur) {
        if (words.size() != 2 && words.size() != 5){
            return Error::kWrongPatternParameters;
        }

        Note note;
        note.start = ToInt(words[0]);
        if (note.start == -1) {
            return Error::kWrongParametersType;
        }

        if (words[1][0] == '@') {
            std::string past_pattern = words[1].substr(1);
            if (past_pattern.size() == 0) {
                return Error::kWrongPatternParameters;
            }
            
            note.is_call = true;
            note.pattern = past_pattern;
            cur.notes.push_back(note);
            return Error::kOk;
        }
        note.is_call = false;
        note.instrument = words[1];
        note.pitch = words[2];

        note.duration = ToInt(words[3]);
        note.velocity = ToInt(words[4]);
        if (std::min(note.duration, note.velocity) == -1) {
            return Error::kWrongParametersType;
        }

        cur.notes.push_back(note);
        return Error::kOk;
    }

    static Error ParseBpm(const std::vector<std::string>& words, Track& track) {
        if (words.size() != 2){
            return Error::kWrongFileStruct;
        }
        int value = ToInt(words[1]);
        if (value <= 0){
            return Error::kWrongParametersType;
        }
        track.bpm = value;
        return Error::kOk;
    }

    static Error CheckInstrument(const std::vector<std::string>& words, bool& in_instrument, bool& in_pattern,
            Instrument& cur_instr) {
        if (in_instrument || in_pattern){
            return Error::kWrongFileStruct;
        }
        if (words.size() != 3){
            return Error::kWrongFileStruct;
        }
        cur_instr = Instrument{};
        cur_instr.name = words[1];
        cur_instr.type = words[2];
        in_instrument = true;
        return Error::kOk;
    }
    static Error CheckPattern(const std::vector<std::string>& words, bool& in_instrument, bool& in_pattern,
            Pattern& cur_pat) {
        if (in_instrument || in_pattern){
            return Error::kWrongFileStruct;
        }
        if (words.size() != 4 || words[2] != "resolution"){
            return Error::kWrongFileStruct;
        }
        int r = ToInt(words[3]);
        if (r <= 0){
            return Error::kWrongParametersType;
        }
        cur_pat = Pattern{};
        cur_pat.name = words[1];
        cur_pat.resolution = r;
        in_pattern = true;
        return Error::kOk;
    }

    static Error CheckEnd(bool& in_instrument, bool& in_pattern, Instrument& cur_instr, Pattern& cur_pat,
            Track& track) {
        if (in_instrument == in_pattern){
            return Error::kWrongFileStruct;
        }

        if (in_instrument) {
            track.instruments.push_back(cur_instr);
            cur_instr = Instrument{};
            in_instrument = false;
            return Error::kOk;
        }
        track.patterns.push_back(cur_pat);
        cur_pat = Pattern{};
        in_pattern = false;
        return Error::kOk;
    }

    ParseResult ParseStream(std::ifstream& file) {
        ParseResult res{ Error::kOk, Track{} };
        Track track;

        if (!file) {
            res.type_error = Error::kReadProblem;
            return res;
        }

        bool in_instrument = false;
        bool in_pattern = false;
        Instrument cur_instr;
        Pattern cur_pat;

        std::string str;
        while (std::getline(file, str) && res.type_error == Error::kOk) {
            str = SkipComment(str);
            std::vector<std::string> words = Split(str);
            if (words.empty()) continue;

            const std::string& head = words[0];

            if (head == "bpm") res.type_error = ParseBpm(words, track);
            else if (head == "instrument"){
                res.type_error = CheckInstrument(words, in_instrument, in_pattern, cur_instr);
            }
            else if (head == "pattern"){
                res.type_error = CheckPattern(words, in_instrument, in_pattern, cur_pat);
            }
            else if (head == "end"){
                res.type_error = CheckEnd(in_instrument, in_pattern, cur_instr, cur_pat, track);
            }
            else if (in_instrument){
                res.type_error = StrInstrument(words, cur_instr);
            }
            else if (in_pattern){
                res.type_error = StrPattern(words, cur_pat);
            }
            else {
                res.type_error = Error::kWrongFileStruct;
            }
        }

        if (res.type_error == Error::kOk && (in_instrument || in_pattern))
            res.type_error = Error::kWrongFileStruct;

        res.track = track;
        return res;
    }

public:
    ParseResult ParsePath(const std::string& file_path) {
        std::ifstream open(file_path);
        ParseResult res{Error::kOk, Track{}};
        if (!open) {
            res.type_error = Error::kReadProblem;
            return res;
        }
        return ParseStream(open);
    }
};
