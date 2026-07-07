#pragma once

#include "output.h"

class NullOutput : public AudioOutput {
public:
    bool open(const OutputConfig &cfg) override;
    bool write(const float *interleaved, uint32_t frames) override;
    void close() override;
    const char *backend_name() const override { return "Null"; }

private:
    uint64_t frames_written_ = 0;
};
