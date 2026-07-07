#include "output_null.h"

#include <cstdio>

bool NullOutput::open(const OutputConfig &cfg)
{
    (void)cfg;
    frames_written_ = 0;
    std::fprintf(stderr, "NullOutput: no PipeWire — audio discarded (install pipewire-devel)\n");
    return true;
}

bool NullOutput::write(const float *interleaved, uint32_t frames)
{
    (void)interleaved;
    frames_written_ += frames;
    return true;
}

void NullOutput::close() {}

AudioOutput *create_null_output()
{
    return new NullOutput();
}
