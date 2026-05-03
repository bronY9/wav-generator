#pragma once
#include "combine_pattern.h"
#include "effects.h"
#include "parameters.h"
#include "notes_table.h"
#include "sample_cache.h"

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

class Renderer {
private:
    static int SecToSamples(float sec, int sample_rate) {
        if (sec <= 0) {
            return 0;
        }
        float x = sec * (float)sample_rate;
        int v = (int)(x + 0.5);
        return v;
    }

    static float Limit(float x) {
        if (x > 1) {
            return 1;
        }
        if (x < -1) {
            return -1;
        }
        return x;
    }

    static bool GetParamStr(const std::vector<Parameter>& params, const std::string& key, std::string& out) {
        return ParamUtils::GetParam(params, key, out);
    }

    static float GetParamFloat(const std::vector<Parameter>& params, const std::string& key, float def) {
        std::string s;
        if (GetParamStr(params, key, s)) {
            return std::stof(s.c_str());
        }
        return def;
    }

    static int GetParamInt(const std::vector<Parameter>& params, const std::string& key, int def) {
        std::string s;
        if (GetParamStr(params, key, s)) {
            return std::stoi(s.c_str());
        }
        return def;
    }

    static float SampleLinear(const std::vector<float>& s, float pos) {
        int n = (int)s.size();
        int i_cur = (int)pos;
        float frac = pos - (float)i_cur;

        if (i_cur < 0 || i_cur >= n) {
            return 0;
        }
        int i_next = i_cur + 1;

        float a = s[i_cur];
        float b = 0;
        if (i_next >= 0 && i_next < n) {
            b = s[i_next];
        }

        return a * (1 - frac) + b * frac;
    }

    static void AttackRelease(std::vector<float>& voice, int note_len, int attack_s, int release_s) {
        int n = (int)voice.size();
        for (int i = 0; i < n; i++) {
            float env = 1;

            if (i < note_len) {
                if (attack_s > 0 && i < attack_s) {
                    env = (float)i / (float)attack_s;
                } else {
                    env = 1;
                }
            } else {
                if (release_s > 0) {
                    int rel = i - note_len;
                    if (rel >= release_s) {
                        env = 0;
                    } else {
                        env = 1 - (float)rel / (float)release_s;
                    }
                } else {
                    env = 0;
                }
            }

            voice[i] *= env;
        }
    }

    static void RenderSine(float freq, int sample_rate, std::vector<float>& out) {
        const double pi = 3.141592653589793;

        double phase = 0;
        double step = 2 * pi * (double)freq / (double)sample_rate;

        for (int i = 0; i < (int)out.size(); i++) {
            out[i] = (float)std::sin(phase);
            phase += step;
        }
    }

    static void RenderTriangle(float freq, int sample_rate, std::vector<float>& out) {
        float phase = 0;
        float step = (float)freq / (float)sample_rate;

        for (int i = 0; i < (int)out.size(); i++) {
            float x = phase;
            float tri = 1 - 4 * (float)std::fabs((double)(x - 0.5));
            out[i] = tri;
            phase += step;
            if (phase >= 1) {
                phase -= 1;
            }
        }
    }

    static void RenderSquare(float freq, int duty, int sample_rate, std::vector<float>& out) {
        if (duty < 0) {
            duty = 0;
        }
        if (duty > 100) {
            duty = 100;
        }

        float duty01 = (float)duty / 100;

        float phase = 0;
        float step = (float)freq / (float)sample_rate;

        for (int i = 0; i < (int)out.size(); i++) {
            if (phase < duty01) {
                out[i] = 1;
            } else {
                out[i] = -1;
            }

            phase += step;
            if (phase >= 1) {
                phase -= 1;
            }
        }
    }

    static void RenderSamplerVoice(const Instrument& inst, const NoteTable& notes, 
            float target_freq, int sample_rate, int voice_len,
            SampleCache& cache, std::vector<float>& out) {
        out.assign(voice_len, 0);

        std::string sample_path;
        std::string root_pitch;
        if (!GetParamStr(inst.params, "sample", sample_path)) {
            return;
        }
        if (!GetParamStr(inst.params, "root", root_pitch)) {
            return;
        }

        std::vector<float> sample;
        if (!cache.GetOrLoad(sample_path, sample)) {
            return;
        }
        float root_freq = GetFreq(notes, root_pitch);

        if (root_freq <= 0) {
            return;
        }

        float step = target_freq / root_freq;

        bool has_loop = false;
        int loop_a = 0;
        int loop_b = 0;

        std::string loop_str;
        if (GetParamStr(inst.params, "loop", loop_str) && ParamUtils::ParseIntPairComma(loop_str, loop_a, loop_b)
                && loop_a >= 0 && loop_b > loop_a) {
            has_loop = true;
        }

        float loop_len = (float)(loop_b - loop_a);
        if (loop_len < 1) {
            loop_len = 1;
        }

        for (int i = 0; i < voice_len; i++) {
            float src = (float)i * step;

            if (!has_loop) {
                if (src >= (float)sample.size()) {
                    out[i] = 0;
                } else {
                    out[i] = SampleLinear(sample, src);
                }
            } else {
                float mapped = src;
                if (mapped >= (float)loop_a) {
                    float x = mapped - (float)loop_a;
                    float k = (float)std::fmod((double)x, (double)loop_len);
                    mapped = (float)loop_a + k;
                }
                out[i] = SampleLinear(sample, mapped);
            }
        }
    }

public:
    static Error Render(const Track& track, const NoteTable& notes, const std::vector<Event>& events, std::vector<float>& out_master) {
        const int sample_rate = 44100;

        out_master.clear();
        int total_len = 1;

        for (int i = 0; i < (int)events.size(); i++) {
            const Event& ev = events[i];

            int idx = FindInstrumentIndex(track, ev.instrument);
            const Instrument& inst = track.instruments[idx];

            float release_sec = GetParamFloat(inst.params, "release", 0);
            int release_s = SecToSamples(release_sec, sample_rate);

            int echo_tail = Effects::MaxEchoDelaySamples(inst, sample_rate);

            int end = ev.start + ev.duration + release_s + echo_tail;
            if (end > total_len) {
                total_len = end;
            }
        }

        out_master.assign(total_len, 0);

        SampleCache cache;

        for (int inst_i = 0; inst_i < (int)track.instruments.size(); inst_i++) {
            const Instrument& inst = track.instruments[inst_i];

            std::vector<float> inst_buf;
            inst_buf.assign(total_len, 0);

            float attack_sec = GetParamFloat(inst.params, "attack", 0);
            float release_sec = GetParamFloat(inst.params, "release", 0);

            int attack_s = SecToSamples(attack_sec, sample_rate);
            int release_s = SecToSamples(release_sec, sample_rate);

            for (int e_i = 0; e_i < (int)events.size(); e_i++) {
                const Event& ev = events[e_i];
                if (ev.instrument != inst.name) {
                    continue;
                }

                float freq = GetFreq(notes, ev.pitch);

                int voice_len = ev.duration + release_s;
                if (voice_len <= 0) {
                    voice_len = 1;
                }

                std::vector<float> voice;
                voice.assign(voice_len, 0);

                if (inst.type == "sine") {
                    RenderSine(freq, sample_rate, voice);
                } else if (inst.type == "triangle") {
                    RenderTriangle(freq, sample_rate, voice);
                } else if (inst.type == "square") {
                    int duty = GetParamInt(inst.params, "duty", 50);
                    RenderSquare(freq, duty, sample_rate, voice);
                } else if (inst.type == "sampler") {
                    RenderSamplerVoice(inst, notes, freq, sample_rate, voice_len, cache, voice);
                } else {
                    return Error::kWrongInstrumentParameters;
                }

                AttackRelease(voice, ev.duration, attack_s, release_s);

                float vel = (float)ev.velocity / 100;
                for (int i = 0; i < (int)voice.size(); i++) {
                    voice[i] *= vel;
                }

                for (int i = 0; i < (int)voice.size(); i++) {
                    int dst = ev.start + i;
                    if (dst >= 0 && dst < (int)inst_buf.size()) {
                        inst_buf[dst] += voice[i];
                    }
                }
            }

            Effects::ApplyAll(inst, sample_rate, inst_buf);

            for (int i = 0; i < (int)out_master.size(); i++) {
                out_master[i] += inst_buf[i];
            }
        }

        for (int i = 0; i < (int)out_master.size(); i++) {
            out_master[i] = Limit(out_master[i]);
        }

        return Error::kOk;
    }
};