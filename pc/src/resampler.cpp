#include "resampler.h"

#include <algorithm>
#include <cmath>

Resampler::Resampler(int src_rate, int dst_rate, int src_channels, int dst_channels)
    : src_rate_(src_rate), dst_rate_(dst_rate),
      src_channels_(src_channels), dst_channels_(dst_channels),
      ratio_(static_cast<double>(src_rate) / static_cast<double>(dst_rate)),
      phase_(0.0), last_sample_(0), have_last_(false)
{
    if (src_rate_ <= 0) src_rate_ = 16000;
    if (dst_rate_ <= 0) dst_rate_ = 48000;
    if (src_channels_ <= 0) src_channels_ = 1;
    if (dst_channels_ <= 0) dst_channels_ = 2;
    ratio_ = static_cast<double>(src_rate_) / static_cast<double>(dst_rate_);
}

void Resampler::process(const int16_t *in, uint32_t in_frames, std::vector<float> &out)
{
    if (!in || in_frames == 0) {
        out.clear();
        return;
    }

    const double step = ratio_;
    std::vector<float> mono;
    mono.reserve(in_frames);

    for (uint32_t i = 0; i < in_frames; ++i)
        mono.push_back(static_cast<float>(in[i]) / 32768.0f);

    out.clear();
    double pos = 0.0;
    while (pos < static_cast<double>(mono.size()) - 1.0) {
        size_t idx = static_cast<size_t>(pos);
        double frac = pos - static_cast<double>(idx);
        float s0 = mono[idx];
        float s1 = mono[std::min(idx + 1, mono.size() - 1)];
        float sample = s0 + static_cast<float>(frac) * (s1 - s0);

        for (int ch = 0; ch < dst_channels_; ++ch)
            out.push_back(sample);

        pos += step;
    }

    last_sample_ = in[in_frames - 1];
    have_last_ = true;
    (void)phase_;
    (void)have_last_;
    (void)last_sample_;
    (void)src_channels_;
}
