#pragma once

#include <cstdint>
#include <vector>

#include "receiver.h"

class JitterBuffer {
public:
    explicit JitterBuffer(size_t capacity = 6);

    void push(const AudioPacket &pkt);
    bool pop(AudioPacket &out);
    size_t size() const { return queue_.size(); }
    void clear();

private:
    std::vector<AudioPacket> queue_;
    size_t capacity_;
};
