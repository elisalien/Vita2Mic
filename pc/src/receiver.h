#pragma once

#include <cstdint>
#include <functional>
#include <string>

struct AudioPacket {
    uint32_t seq;
    uint16_t sample_rate;
    uint8_t  channels;
    uint8_t  bits;
    uint16_t sample_count;
    uint64_t timestamp_us;
    int16_t  samples[512];
};

class Receiver {
public:
    using PacketCallback = std::function<void(const AudioPacket &)>;

    Receiver();
    ~Receiver();

    bool bind(uint16_t port);
    void set_callback(PacketCallback cb);
    bool poll();

    uint32_t packets_received() const { return packets_received_; }
    uint32_t packets_lost() const { return packets_lost_; }
    uint32_t last_seq() const { return last_seq_; }

private:
    int fd_;
    PacketCallback callback_;
    uint32_t packets_received_;
    uint32_t packets_lost_;
    uint32_t last_seq_;
    bool have_seq_;
};
