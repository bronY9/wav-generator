#pragma once
#include <vector>
#include <string>

struct Parameter {
    std::string key;
    std::string value;
};

struct Effect {
    std::string type;
    std::vector<Parameter> params;
};

struct Instrument {
    std::string name;
    std::string sample_path;
    std::string type;
    std::vector<Parameter> params;
    std::vector<Effect> effects;
};