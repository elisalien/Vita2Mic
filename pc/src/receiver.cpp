#include "receiver.h"

#include <cstring>

extern "C" {
#include "../../protocol/v2m_protocol.h"
}

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using socklen_t = int;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
#ifdef _WIN32
bool wsa_started = false;
#endif
}

Receiver::Receiver()
    : fd_(-1), packets_received_(0), packets_lost_(0),
      last_seq_(0), have_seq_(false)
{
#ifdef _WIN32
    if (!wsa_started) {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        wsa_started = true;
    }
#endif
}

Receiver::~Receiver()
{
    if (fd_ >= 0) {
#ifdef _WIN32
        closesocket(fd_);
#else
        close(fd_);
#endif
        fd_ = -1;
    }
}

bool Receiver::bind(uint16_t port)
{
    fd_ = static_cast<int>(socket(AF_INET, SOCK_DGRAM, 0));
    if (fd_ < 0)
        return false;

    int on = 1;
    setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char *>(&on), sizeof(on));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (::bind(fd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
#ifdef _WIN32
        closesocket(fd_);
#else
        close(fd_);
#endif
        fd_ = -1;
        return false;
    }
    return true;
}

void Receiver::set_callback(PacketCallback cb)
{
    callback_ = std::move(cb);
}

bool Receiver::poll()
{
    if (fd_ < 0 || !callback_)
        return false;

    uint8_t buf[sizeof(V2M_PacketHeader) + V2M_MAX_PAYLOAD];
    sockaddr_in from{};
    socklen_t from_len = sizeof(from);

    int n = recvfrom(fd_, reinterpret_cast<char *>(buf), sizeof(buf), 0,
                     reinterpret_cast<sockaddr *>(&from), &from_len);
    if (n < static_cast<int>(sizeof(V2M_PacketHeader)))
        return false;

    const auto *hdr = reinterpret_cast<const V2M_PacketHeader *>(buf);
    if (hdr->magic != V2M_MAGIC || hdr->version != V2M_VERSION)
        return false;

    if (hdr->packet_type == V2M_PKT_HELLO) {
        have_seq_ = false;
        return true;
    }
    if (hdr->packet_type == V2M_PKT_BYE)
        return true;
    if (hdr->packet_type != V2M_PKT_AUDIO)
        return false;

    if (n < static_cast<int>(sizeof(V2M_PacketHeader) + hdr->frag_size))
        return false;

    if (have_seq_ && hdr->seq > last_seq_ + 1)
        packets_lost_ += hdr->seq - last_seq_ - 1;
    last_seq_ = hdr->seq;
    have_seq_ = true;
    packets_received_++;

    AudioPacket pkt{};
    pkt.seq = hdr->seq;
    pkt.sample_rate = hdr->sample_rate;
    pkt.channels = hdr->channels;
    pkt.bits = hdr->bits;
    pkt.sample_count = hdr->sample_count;
    pkt.timestamp_us = hdr->timestamp_us;

    const auto *pcm = reinterpret_cast<const int16_t *>(
        buf + sizeof(V2M_PacketHeader));
    uint16_t count = hdr->sample_count;
    if (count > 512) count = 512;
    std::memcpy(pkt.samples, pcm, count * sizeof(int16_t));

    callback_(pkt);
    return true;
}
