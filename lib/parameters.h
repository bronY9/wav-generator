#pragma once
#include "instrument.h"
#include <string>
#include <vector>
#include <cstdlib>

class ParamUtils {
public:
    static bool GetParam(const std::vector<Parameter>& params, const std::string& key, std::string& out_value) {
        for (int i = 0; i < (int)params.size(); i++) {
            if (params[i].key == key) {
                out_value = params[i].value;
                return true;
            }
        }
        return false;
    }

    static bool ParseInt(const std::string& s, int& out_value) {
        size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size()) {
            return false;
        }
        out_value = v;
        return true;
    }

    static bool ParseIntPairComma(const std::string& s, int& a, int& b) {
        size_t comma = s.find(',');
        if (comma == std::string::npos) {
            return false;
        }
        std::string left = s.substr(0, comma);
        std::string right = s.substr(comma + 1);
        if (!ParseInt(left, a)) {
            return false;
        }
        if (!ParseInt(right, b)) {
            return false;
        }
        return true;
    }
};
