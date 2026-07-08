#include "jitter_buffer.h"
#include "output.h"
#include "receiver.h"
#include "resampler.h"

extern "C" {
#include "../../protocol/v2m_protocol.h"
}

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#if defined(V2M_HAVE_PIPEWIRE) && !defined(_WIN32)
#include <cstdlib>
#endif

#ifdef _WIN32
#include <winsock2.h>
#endif

static volatile sig_atomic_t g_running = 1;

static void on_signal(int) { g_running = 0; }

static void print_usage(const char *argv0)
{
    std::fprintf(stderr,
        "Usage: %s [options]\n"
        "  --port PORT         UDP listen port (default %d)\n"
        "  --rate RATE         Output sample rate (default 48000)\n"
        "  --channels N        Output channels (default 2)\n"
        "  --jitter N          Jitter buffer packets (default 3)\n"
        "  --device NAME       Output device name substring\n"
        "  --set-default       Set Vita2MIC as default input (Linux/Pulse)\n"
        "  --list-devices      List available output devices and exit\n",
        argv0, V2M_DEFAULT_PORT);
}

int main(int argc, char **argv)
{
    uint16_t port = V2M_DEFAULT_PORT;
    int out_rate = 48000;
    int out_channels = 2;
    size_t jitter_packets = 3;
    std::string device_name;
    bool set_default = false;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc)
            port = static_cast<uint16_t>(std::atoi(argv[++i]));
        else if (std::strcmp(argv[i], "--rate") == 0 && i + 1 < argc)
            out_rate = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--channels") == 0 && i + 1 < argc)
            out_channels = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--jitter") == 0 && i + 1 < argc)
            jitter_packets = static_cast<size_t>(std::atoi(argv[++i]));
        else if (std::strcmp(argv[i], "--device") == 0 && i + 1 < argc)
            device_name = argv[++i];
        else if (std::strcmp(argv[i], "--set-default") == 0)
            set_default = true;
        else if (std::strcmp(argv[i], "--help") == 0 ||
                 std::strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    std::signal(SIGINT, on_signal);
#ifndef _WIN32
    std::signal(SIGTERM, on_signal);
#endif

    Receiver receiver;
    if (!receiver.bind(port)) {
        std::cerr << "Failed to bind UDP port " << port << std::endl;
        return 1;
    }

    OutputConfig ocfg;
    ocfg.sample_rate = out_rate;
    ocfg.channels = out_channels;
    ocfg.device_name = device_name;

    AudioOutput *output = create_audio_output();
    if (!output->open(ocfg)) {
        std::cerr << "Failed to open " << output->backend_name()
                  << " output. See README for driver setup." << std::endl;
        delete output;
        return 1;
    }

    JitterBuffer jitter(jitter_packets);
    Resampler resampler(V2M_DEFAULT_RATE, out_rate, 1, out_channels);
    std::vector<float> pcm_out;

    int16_t last_samples[512] = {};
    uint16_t last_count = 0;
    bool have_last = false;

    receiver.set_callback([&](const AudioPacket &pkt) {
        jitter.push(pkt);
    });

    std::cout << "Vita2MIC PC receiver listening on UDP " << port
              << " via " << output->backend_name() << std::endl;

#if defined(V2M_HAVE_PIPEWIRE) && !defined(_WIN32)
    if (set_default) {
        int rc = std::system("pactl set-default-source vita2mic");
        if (rc == 0)
            std::cout << "Default input set to vita2mic" << std::endl;
        else
            std::cerr << "Could not set default source (is pipewire-pulse installed?)"
                      << std::endl;
    }
    std::cout << "Audacity/ALSA tip: select recording device \"pipewire\" or "
                 "\"default\" (not \"Vita2MIC\").\n"
              << "Run with --set-default or: pactl set-default-source vita2mic"
              << std::endl;
#endif

    auto last_log = std::chrono::steady_clock::now();

    while (g_running) {
        while (receiver.poll()) {}

        AudioPacket pkt;
        if (!jitter.pop(pkt)) {
            if (have_last) {
                resampler.process(last_samples, last_count, pcm_out);
                if (!pcm_out.empty())
                    output->write(pcm_out.data(),
                                  static_cast<uint32_t>(pcm_out.size() / out_channels));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        have_last = true;
        last_count = pkt.sample_count;
        std::memcpy(last_samples, pkt.samples, last_count * sizeof(int16_t));

        resampler.process(pkt.samples, pkt.sample_count, pcm_out);
        if (!pcm_out.empty()) {
            output->write(pcm_out.data(),
                          static_cast<uint32_t>(pcm_out.size() / out_channels));
        }

        auto now = std::chrono::steady_clock::now();
        if (now - last_log > std::chrono::seconds(5)) {
            std::cout << "rx=" << receiver.packets_received()
                      << " lost=" << receiver.packets_lost()
                      << " jitter=" << jitter.size() << std::endl;
            last_log = now;
        }
    }

    output->close();
    delete output;
    return 0;
}
