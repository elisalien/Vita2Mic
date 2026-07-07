#pragma once

#include <cstdint>
#include <vector>

class Resampler {
public:
    Resampler(int src_rate, int dst_rate, int src_channels, int dst_channels);

    void process(const int16_t *in, uint32_t in_frames, std::vector<float> &out);

private:
    int src_rate_;
    int dst_rate_;
    int src_channels_;
    int dst_channels_;
    double ratio_;
    double phase_;
    int16_t last_sample_;
    bool have_last_;
};
