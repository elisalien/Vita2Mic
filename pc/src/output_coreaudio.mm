#include "output.h"

#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>

#include <cstring>
#include <string>
#include <vector>

class CoreAudioOutput : public AudioOutput {
public:
    CoreAudioOutput() = default;
    ~CoreAudioOutput() override { close(); }

    bool open(const OutputConfig &cfg) override;
    bool write(const float *interleaved, uint32_t frames) override;
    void close() override;
    const char *backend_name() const override { return "CoreAudio"; }

private:
    static OSStatus render_cb(void *ctx, AudioUnitRenderActionFlags *,
                              const AudioTimeStamp *, UInt32 bus,
                              UInt32 frames, AudioBufferList *data);

    AudioUnit unit_ = nullptr;
    AudioDeviceID device_id_ = kAudioObjectUnknown;
    int sample_rate_ = 48000;
    int channels_ = 2;
    std::vector<float> pending_;
};

OSStatus CoreAudioOutput::render_cb(void *ctx, AudioUnitRenderActionFlags *,
                                    const AudioTimeStamp *, UInt32,
                                    UInt32 frames, AudioBufferList *data)
{
    auto *self = static_cast<CoreAudioOutput *>(ctx);
    float *dst = static_cast<float *>(data->mBuffers[0].mData);
    uint32_t need = frames * self->channels_;

    if (self->pending_.size() >= need) {
        std::memcpy(dst, self->pending_.data(), need * sizeof(float));
        self->pending_.erase(self->pending_.begin(),
                             self->pending_.begin() + need);
    } else {
        uint32_t avail = static_cast<uint32_t>(self->pending_.size());
        if (avail > 0) {
            std::memcpy(dst, self->pending_.data(), avail * sizeof(float));
            self->pending_.clear();
        }
        if (avail < need)
            std::memset(dst + avail, 0, (need - avail) * sizeof(float));
    }
    return noErr;
}

static AudioDeviceID find_device(const std::string &hint)
{
    AudioObjectPropertyAddress addr = {
        kAudioHardwarePropertyDevices,
        kAudioObjectPropertyScopeGlobal,
        kAudioObjectPropertyElementMain
    };

    UInt32 data_size = 0;
    if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &addr,
                                       0, nullptr, &data_size) != noErr)
        return kAudioObjectUnknown;

    int count = data_size / sizeof(AudioDeviceID);
    std::vector<AudioDeviceID> devices(count);
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &addr,
                                   0, nullptr, &data_size,
                                   devices.data()) != noErr)
        return kAudioObjectUnknown;

    AudioDeviceID fallback = kAudioObjectUnknown;
    for (AudioDeviceID dev : devices) {
        addr.mSelector = kAudioDevicePropertyDeviceNameCFString;
        CFStringRef name = nullptr;
        data_size = sizeof(name);
        if (AudioObjectGetPropertyData(dev, &addr, 0, nullptr,
                                       &data_size, &name) != noErr)
            continue;

        char buf[256];
        if (!CFStringGetCString(name, buf, sizeof(buf), kCFStringEncodingUTF8)) {
            CFRelease(name);
            continue;
        }
        CFRelease(name);

        if (!hint.empty() && strstr(buf, hint.c_str()) != nullptr)
            return dev;
        if (fallback == kAudioObjectUnknown &&
            (strstr(buf, "BlackHole") != nullptr ||
             strstr(buf, "VB-Cable") != nullptr))
            fallback = dev;
    }
    return fallback;
}

bool CoreAudioOutput::open(const OutputConfig &cfg)
{
    close();
    sample_rate_ = cfg.sample_rate > 0 ? cfg.sample_rate : 48000;
    channels_ = cfg.channels > 0 ? cfg.channels : 2;

    device_id_ = find_device(cfg.device_name);
    if (device_id_ == kAudioObjectUnknown)
        return false;

    AudioComponentDescription desc{};
    desc.componentType = kAudioUnitType_Output;
    desc.componentSubType = kAudioUnitSubType_HALOutput;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;

    AudioComponent comp = AudioComponentFindNext(nullptr, &desc);
    if (!comp)
        return false;
    if (AudioComponentInstanceNew(comp, &unit_) != noErr)
        return false;

    UInt32 enable = 1;
    AudioUnitSetProperty(unit_, kAudioOutputUnitProperty_EnableIO,
                         kAudioUnitScope_Output, 0, &enable, sizeof(enable));
    enable = 0;
    AudioUnitSetProperty(unit_, kAudioOutputUnitProperty_EnableIO,
                         kAudioUnitScope_Input, 1, &enable, sizeof(enable));

    if (AudioUnitSetProperty(unit_, kAudioOutputUnitProperty_CurrentDevice,
                             kAudioUnitScope_Global, 0,
                             &device_id_, sizeof(device_id_)) != noErr) {
        close();
        return false;
    }

    AudioStreamBasicDescription asbd{};
    asbd.mSampleRate = sample_rate_;
    asbd.mFormatID = kAudioFormatLinearPCM;
    asbd.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    asbd.mBitsPerChannel = 32;
    asbd.mChannelsPerFrame = channels_;
    asbd.mFramesPerPacket = 1;
    asbd.mBytesPerFrame = channels_ * sizeof(float);
    asbd.mBytesPerPacket = asbd.mBytesPerFrame;

    AudioUnitSetProperty(unit_, kAudioUnitProperty_StreamFormat,
                         kAudioUnitScope_Input, 0, &asbd, sizeof(asbd));

    AURenderCallbackStruct cb{};
    cb.inputProc = render_cb;
    cb.inputProcRefCon = this;
    AudioUnitSetProperty(unit_, kAudioUnitProperty_SetRenderCallback,
                         kAudioUnitScope_Input, 0, &cb, sizeof(cb));

    if (AudioUnitInitialize(unit_) != noErr) {
        close();
        return false;
    }
    if (AudioOutputUnitStart(unit_) != noErr) {
        close();
        return false;
    }
    return true;
}

bool CoreAudioOutput::write(const float *interleaved, uint32_t frames)
{
    if (!unit_ || !interleaved || frames == 0)
        return false;
    pending_.insert(pending_.end(), interleaved,
                    interleaved + frames * channels_);
    return true;
}

void CoreAudioOutput::close()
{
    if (unit_) {
        AudioOutputUnitStop(unit_);
        AudioUnitUninitialize(unit_);
        AudioComponentInstanceDispose(unit_);
        unit_ = nullptr;
    }
    pending_.clear();
    device_id_ = kAudioObjectUnknown;
}

AudioOutput *create_coreaudio_output()
{
    return new CoreAudioOutput();
}
