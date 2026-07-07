#include "output.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>

#include <cstring>
#include <string>
#include <vector>

#pragma comment(lib, "ole32.lib")

class WasapiOutput : public AudioOutput {
public:
    WasapiOutput() = default;
    ~WasapiOutput() override { close(); }

    bool open(const OutputConfig &cfg) override;
    bool write(const float *interleaved, uint32_t frames) override;
    void close() override;
    const char *backend_name() const override { return "WASAPI"; }

private:
    bool find_render_device(IMMDevice **out, const std::string &hint);

    IMMDeviceEnumerator *enumerator_ = nullptr;
    IMMDevice *device_ = nullptr;
    IAudioClient *client_ = nullptr;
    IAudioRenderClient *render_ = nullptr;
    WAVEFORMATEX *format_ = nullptr;
    UINT32 buffer_frames_ = 0;
    int channels_ = 2;
    bool com_init_ = false;
};

bool WasapiOutput::find_render_device(IMMDevice **out, const std::string &hint)
{
    IMMDeviceCollection *collection = nullptr;
    if (enumerator_->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE,
                                        &collection) != S_OK)
        return false;

    UINT count = 0;
    collection->GetCount(&count);

    IMMDevice *fallback = nullptr;
    for (UINT i = 0; i < count; ++i) {
        IMMDevice *dev = nullptr;
        if (collection->Item(i, &dev) != S_OK)
            continue;

        IPropertyStore *store = nullptr;
        if (dev->OpenPropertyStore(STGM_READ, &store) == S_OK) {
            PROPVARIANT var;
            PropVariantInit(&var);
            if (store->GetValue(PKEY_Device_FriendlyName, &var) == S_OK &&
                var.vt == VT_LPWSTR) {
                char name[256];
                WideCharToMultiByte(CP_UTF8, 0, var.pwszVal, -1,
                                    name, sizeof(name), nullptr, nullptr);
                if (!hint.empty() &&
                    strstr(name, hint.c_str()) != nullptr) {
                    *out = dev;
                    PropVariantClear(&var);
                    store->Release();
                    collection->Release();
                    return true;
                }
                if (!fallback &&
                    (strstr(name, "CABLE Input") != nullptr ||
                     strstr(name, "Virtual") != nullptr ||
                     strstr(name, "VB-Audio") != nullptr)) {
                    fallback = dev;
                    dev = nullptr;
                }
            }
            PropVariantClear(&var);
            store->Release();
        }
        if (dev)
            dev->Release();
    }
    collection->Release();

    if (fallback) {
        *out = fallback;
        return true;
    }
    return false;
}

bool WasapiOutput::open(const OutputConfig &cfg)
{
    close();
    channels_ = cfg.channels > 0 ? cfg.channels : 2;

    if (CoInitializeEx(nullptr, COINIT_MULTITHREADED) == S_OK ||
        CoInitializeEx(nullptr, COINIT_MULTITHREADED) == S_FALSE)
        com_init_ = true;

    if (CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                         __uuidof(IMMDeviceEnumerator),
                         reinterpret_cast<void **>(&enumerator_)) != S_OK)
        return false;

    if (!find_render_device(&device_, cfg.device_name)) {
        if (enumerator_->GetDefaultAudioEndpoint(eRender, eConsole,
                                                 &device_) != S_OK)
            return false;
    }

    if (device_->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                          reinterpret_cast<void **>(&client_)) != S_OK)
        return false;

    if (client_->GetMixFormat(&format_) != S_OK)
        return false;

    format_->nChannels = static_cast<WORD>(channels_);
    format_->nSamplesPerSec = cfg.sample_rate > 0 ? cfg.sample_rate : 48000;
    format_->wBitsPerSample = 32;
    format_->nBlockAlign = format_->nChannels * format_->wBitsPerSample / 8;
    format_->nAvgBytesPerSec = format_->nSamplesPerSec * format_->nBlockAlign;
    format_->wFormatTag = WAVE_FORMAT_IEEE_FLOAT;

    REFERENCE_TIME buffer_duration = 100000; /* 10 ms */
    if (client_->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, buffer_duration,
                            0, format_, nullptr) != S_OK)
        return false;

    if (client_->GetBufferSize(&buffer_frames_) != S_OK)
        return false;

    if (client_->GetService(__uuidof(IAudioRenderClient),
                            reinterpret_cast<void **>(&render_)) != S_OK)
        return false;

    if (client_->Start() != S_OK)
        return false;

    return true;
}

bool WasapiOutput::write(const float *interleaved, uint32_t frames)
{
    if (!render_ || !interleaved || frames == 0)
        return false;

    UINT32 padding = 0;
    if (client_->GetCurrentPadding(&padding) != S_OK)
        return false;

    UINT32 avail = buffer_frames_ - padding;
    if (avail == 0)
        return true;

    UINT32 to_write = frames < avail ? frames : avail;
    BYTE *data = nullptr;
    if (render_->GetBuffer(to_write, &data) != S_OK)
        return false;

    std::memcpy(data, interleaved, to_write * channels_ * sizeof(float));
    render_->ReleaseBuffer(to_write, 0);
    return true;
}

void WasapiOutput::close()
{
    if (client_)
        client_->Stop();

    if (render_) { render_->Release(); render_ = nullptr; }
    if (client_) { client_->Release(); client_ = nullptr; }
    if (device_) { device_->Release(); device_ = nullptr; }
    if (enumerator_) { enumerator_->Release(); enumerator_ = nullptr; }
    if (format_) { CoTaskMemFree(format_); format_ = nullptr; }

    if (com_init_) {
        CoUninitialize();
        com_init_ = false;
    }
}

AudioOutput *create_wasapi_output()
{
    return new WasapiOutput();
}
