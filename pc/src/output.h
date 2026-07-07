#pragma once

#include <cstdint>
#include <string>

struct OutputConfig {
    int sample_rate = 48000;
    int channels = 2;
    std::string device_name;
};

class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    virtual bool open(const OutputConfig &cfg) = 0;
    virtual bool write(const float *interleaved, uint32_t frames) = 0;
    virtual void close() = 0;
    virtual const char *backend_name() const = 0;
};

AudioOutput *create_audio_output();
