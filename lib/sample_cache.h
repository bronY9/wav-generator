#pragma once
#include "wav_file.h"
#include <string>
#include <vector>

class SampleCache {
private:
    struct Samples {
        std::string path;
        std::vector<float> samples;
    };

    std::vector<Samples> archive;

public:
    bool GetOrLoad(const std::string& path, std::vector<float>& out_samples) {
        for (int i = 0; i < (int)archive.size(); i++) {
            if (archive[i].path == path) {
                out_samples = archive[i].samples;
                return true;
            }
        }

        std::vector<float> tmp;
        WavError w = WavFile::ReadWav(path, tmp);
        if (w != WavError::kOk) {
            return false;
        }

        Samples s;
        s.path = path;
        s.samples = tmp;
        archive.push_back(s);

        out_samples = tmp;
        return true;
    }
};
