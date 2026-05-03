#pragma once
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

enum class WavError {
    kOk = 0,
    kOpenFailed,
    kBadHeader,
    kUnsupportedFormat
};

class WavFile {
private:
    static void WriteFourBlocks(std::ostream& out, const char s[4]) {
        out.write(s, 4);
    }

    static void Write16(std::ostream& out, uint16_t x) {
        char b[2];
        b[0] = (char)(x & 255);
        b[1] = (char)((x >> 8) & 255);
        out.write(b, 2);
    }

    static void Write32(std::ostream& out, uint32_t x) {
        char b[4];
        b[0] = (char)(x & 255);
        b[1] = (char)((x >> 8) & 255);
        b[2] = (char)((x >> 16) & 255);
        b[3] = (char)((x >> 24) & 255);
        out.write(b, 4);
    }

    static bool ReadExactly(std::istream& in, void* dst, std::size_t n) {
        in.read((char*)dst, (std::streamsize)n);
        return in.good();
    }

    static uint16_t Read16(std::istream& in, bool& ok) {
        unsigned char b[2];
        ok = ReadExactly(in, b, 2);
        if (!ok) {
            return 0;
        }
        return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
    }

    static uint32_t Read32(std::istream& in, bool& ok) {
        unsigned char b[4];
        ok = ReadExactly(in, b, 4);
        if (!ok) {
            return 0;
        }
        return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    }

    static int16_t FloatToI16(float x) {
        x = x > 1 ? 1 : x;
        x = x < -1 ? -1 : x;
        int v = (int)(x * 32767);
        return (int16_t)v;
    }

    static float I16ToFloat(int16_t s) {
        return (float)s / 32768;
    }

public:
    static WavError WriteWav(const std::string& path, const std::vector<float>& samples) {
        const uint32_t sample_rate = 44100;
        const uint16_t channels = 1;
        const uint16_t bits_per_sample = 16;
        const uint16_t audio_format = 1;

        const uint16_t block_align = (uint16_t)(channels * (bits_per_sample / 8));
        const uint32_t byte_rate = sample_rate * (uint32_t)block_align;

        const uint32_t data_size = (uint32_t)(samples.size() * sizeof(int16_t));
        const uint32_t riff_size = 36 + data_size;

        std::ofstream out(path, std::ios::binary);
        if (!out) {
            return WavError::kOpenFailed;
        }

        WriteFourBlocks(out, "RIFF");
        Write32(out, riff_size);
        WriteFourBlocks(out, "WAVE");

        WriteFourBlocks(out, "fmt ");
        Write32(out, 16);
        Write16(out, audio_format);
        Write16(out, channels);
        Write32(out, sample_rate);
        Write32(out, byte_rate);
        Write16(out, block_align);
        Write16(out, bits_per_sample);

        WriteFourBlocks(out, "data");
        Write32(out, data_size);

        for (float x : samples) {
            int16_t s = FloatToI16(x);
            Write16(out, (uint16_t)s);
        }
        return WavError::kOk;
    }

    static WavError ReadWav(const std::string& path, std::vector<float>& out_samples) {
        out_samples.clear();

        std::ifstream in(path, std::ios::binary);
        if (!in) {
            return WavError::kOpenFailed;
        }

        char riff[4];
        char wave[4];
        char fmt_id[4];

        if (!ReadExactly(in, riff, 4)) {
            return WavError::kBadHeader;
        }

        bool ok = true;
        Read32(in, ok);
        if (!ok) {
            return WavError::kBadHeader;
        }
        if (!ReadExactly(in, wave, 4)) {
            return WavError::kBadHeader;
        }
        if (!ReadExactly(in, fmt_id, 4)) {
            return WavError::kBadHeader;
        }
        uint32_t fmt_size = Read32(in, ok);
        uint16_t audio_format = Read16(in, ok);
        uint16_t channels = Read16(in, ok);
        uint32_t sample_rate = Read32(in, ok);
        Read32(in, ok);
        Read16(in, ok);
        uint16_t bits_per_sample = Read16(in, ok);
        if (!ok) {
            return WavError::kBadHeader;
        }

        if (fmt_size > 16) {
            uint32_t extra = fmt_size - 16;
            in.seekg((std::streamoff)extra, std::ios::cur);

            if (!in.good()) {
                return WavError::kBadHeader;
            }
        }

        if (audio_format != 1 || channels != 1 || sample_rate != 44100 || bits_per_sample != 16) {
            return WavError::kUnsupportedFormat;
        }

        char data_id[4];
        if (!ReadExactly(in, data_id, 4)) {
            return WavError::kBadHeader;
        }
        uint32_t data_size = Read32(in, ok);
        if (!ok) {
            return WavError::kBadHeader;
        }
        uint32_t num_samples = data_size / 2;
        out_samples.resize(num_samples);

        for (uint32_t i = 0; i < num_samples; ++i) {
            int16_t s = (int16_t)Read16(in, ok);
            out_samples[i] = I16ToFloat(s);
        }

        return WavError::kOk;
    }
};
