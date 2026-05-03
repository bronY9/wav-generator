#pragma once
#include "instrument.h"
#include "parameters.h"
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

class Effects {
private:
    static bool GetStr(const std::vector<Parameter>& params, const std::string& key, std::string& out) {
        return ParamUtils::GetParam(params, key, out);
    }

    static float GetFloat(const std::vector<Parameter>& params, const std::string& key) {
        std::string s;
        GetStr(params, key, s);
        return std::stof(s.c_str());
    }

    static int SecToSamples(float sec, int sample_rate) {
        if (sec <= 0) {
            return 0;
        }
        float x = sec * (float)sample_rate;
        int v = (int)(x + 0.5);
        return v;
    }

public:
    static int MaxEchoDelaySamples(const Instrument& inst, int sample_rate) {
        int best = 0;

        for (int i = 0; i < (int)inst.effects.size(); i++) {
            const Effect& e = inst.effects[i];
            if (e.type == "echo") {
                float delay = GetFloat(e.params, "delay");
                int d = SecToSamples(delay, sample_rate);
                if (d > best) {
                    best = d;
                }
            }
        }

        return best;
    }

    static void ApplyAll(const Instrument& inst, int sample_rate, std::vector<float>& buf) {
        for (int i = 0; i < (int)inst.effects.size(); i++) {
            const Effect& e = inst.effects[i];

            if (e.type == "gain") {
                float g = GetFloat(e.params, "gain");
                for (int j = 0; j < (int)buf.size(); j++) {
                    buf[j] *= g;
                }
            } else if (e.type == "echo") {
                float delay = GetFloat(e.params, "delay");
                float decay = GetFloat(e.params, "decay");

                int d = SecToSamples(delay, sample_rate);
                if (d > 0) {
                    std::vector<float> src = buf;
                    for (int j = d; j < (int)buf.size(); j++) {
                        buf[j] = src[j] + decay * src[j - d];
                    }
                }
            } else if (e.type == "tremolo") {
                float freq = GetFloat(e.params, "freq");
                float depth = GetFloat(e.params, "depth");

                const double pi = 3.141592653589793;
                for (int j = 0; j < (int)buf.size(); j++) {
                    double t = (double)j / (double)sample_rate;
                    double m = 1 - (double)depth + (double)depth * std::sin(2 * pi * (double)freq * t);
                    buf[j] = (float)((double)buf[j] * m);
                }
            }
        }
    }
};
