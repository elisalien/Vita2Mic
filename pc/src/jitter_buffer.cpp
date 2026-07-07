#include "jitter_buffer.h"

JitterBuffer::JitterBuffer(size_t capacity)
    : capacity_(capacity > 0 ? capacity : 1)
{
}

void JitterBuffer::push(const AudioPacket &pkt)
{
    if (queue_.size() >= capacity_)
        queue_.erase(queue_.begin());
    queue_.push_back(pkt);
}

bool JitterBuffer::pop(AudioPacket &out)
{
    if (queue_.empty())
        return false;
    out = queue_.front();
    queue_.erase(queue_.begin());
    return true;
}

void JitterBuffer::clear()
{
    queue_.clear();
}
