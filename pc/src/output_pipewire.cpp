#include "output.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <spa/param/props.h>
#include <spa/utils/defs.h>

#include <cstring>
#include <cstdio>
#include <mutex>
#include <vector>

class PipeWireOutput : public AudioOutput {
public:
    PipeWireOutput() = default;
    ~PipeWireOutput() override { close(); }

    bool open(const OutputConfig &cfg) override;
    bool write(const float *interleaved, uint32_t frames) override;
    void close() override;
    const char *backend_name() const override { return "PipeWire"; }

private:
    static void on_process(void *userdata);
    static void on_state_changed(void *userdata, enum pw_stream_state old,
                                 enum pw_stream_state state, const char *err);

    pw_main_loop *loop_ = nullptr;
    pw_context *context_ = nullptr;
    pw_core *core_ = nullptr;
    pw_stream *stream_ = nullptr;
    pw_thread_loop *thread_loop_ = nullptr;

    int sample_rate_ = 48000;
    int channels_ = 2;
    std::mutex pending_mutex_;
    std::vector<float> pending_;
    bool streaming_ = false;
};

void PipeWireOutput::on_state_changed(void *userdata, enum pw_stream_state,
                                      enum pw_stream_state state, const char *)
{
    auto *self = static_cast<PipeWireOutput *>(userdata);
    self->streaming_ = (state == PW_STREAM_STATE_STREAMING);
}

void PipeWireOutput::on_process(void *userdata)
{
    auto *self = static_cast<PipeWireOutput *>(userdata);
    struct pw_buffer *b = pw_stream_dequeue_buffer(self->stream_);
    if (!b)
        return;

    struct spa_buffer *buf = b->buffer;
    float *dst = static_cast<float *>(buf->datas[0].data);
    uint32_t max_frames = buf->datas[0].maxsize / (sizeof(float) * self->channels_);

    std::lock_guard<std::mutex> lock(self->pending_mutex_);
    uint32_t frames = max_frames;
    uint32_t need = frames * self->channels_;
    if (self->pending_.size() < need) {
        uint32_t avail = static_cast<uint32_t>(self->pending_.size() / self->channels_);
        frames = avail;
        need = frames * self->channels_;
    }

    if (frames > 0) {
        std::memcpy(dst, self->pending_.data(), need * sizeof(float));
        self->pending_.erase(self->pending_.begin(),
                             self->pending_.begin() + need);
    } else {
        std::memset(dst, 0, max_frames * self->channels_ * sizeof(float));
        frames = max_frames;
    }

    buf->datas[0].chunk.offset = 0;
    buf->datas[0].chunk.stride = self->channels_ * sizeof(float);
    buf->datas[0].chunk.size = frames * self->channels_ * sizeof(float);
    pw_stream_queue_buffer(self->stream_, b);
}

bool PipeWireOutput::open(const OutputConfig &cfg)
{
    close();
    sample_rate_ = cfg.sample_rate > 0 ? cfg.sample_rate : 48000;
    channels_ = cfg.channels > 0 ? cfg.channels : 2;

    pw_init(nullptr, nullptr);

    thread_loop_ = pw_thread_loop_new("vita2mic-pw", nullptr);
    if (!thread_loop_)
        return false;

    loop_ = pw_thread_loop_get_loop(thread_loop_);
    pw_thread_loop_start(thread_loop_);

    pw_thread_loop_lock(thread_loop_);
    context_ = pw_context_new(loop_, nullptr, 0);
    if (!context_) {
        pw_thread_loop_unlock(thread_loop_);
        return false;
    }

    core_ = pw_context_connect(context_, nullptr, 0);
    if (!core_) {
        pw_thread_loop_unlock(thread_loop_);
        return false;
    }

    char rate_str[16];
    std::snprintf(rate_str, sizeof(rate_str), "%d", sample_rate_);
    char ch_str[8];
    std::snprintf(ch_str, sizeof(ch_str), "%d", channels_);

    struct pw_properties *props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Communication",
        PW_KEY_MEDIA_NAME, "Vita2MIC",
        PW_KEY_NODE_NAME, "vita2mic",
        PW_KEY_NODE_DESCRIPTION, "Vita2MIC",
        PW_KEY_AUDIO_CHANNELS, ch_str,
        PW_KEY_AUDIO_RATE, rate_str,
        nullptr);

    stream_ = pw_stream_new(core_, "Vita2MIC", props);
    if (!stream_) {
        pw_thread_loop_unlock(thread_loop_);
        return false;
    }

    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    const struct spa_pod *params[1];
    params[0] = spa_format_audio_raw_build(
        &b, SPA_PARAM_EnumFormat,
        &SPA_AUDIO_INFO_RAW_INIT(
            .format = SPA_AUDIO_FORMAT_F32,
            .channels = static_cast<uint32_t>(channels_),
            .rate = static_cast<uint32_t>(sample_rate_)));

    static const pw_stream_events events = {
        PW_VERSION_STREAM_EVENTS,
        .state_changed = on_state_changed,
        .process = on_process,
    };
    pw_stream_add_listener(stream_, nullptr, &events, this);

    if (pw_stream_connect(stream_, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                          static_cast<pw_stream_flags>(
                              PW_STREAM_FLAG_AUTOCONNECT |
                              PW_STREAM_FLAG_MAP_BUFFERS),
                          params, 1) < 0) {
        pw_thread_loop_unlock(thread_loop_);
        return false;
    }

    pw_thread_loop_unlock(thread_loop_);
    return true;
}

bool PipeWireOutput::write(const float *interleaved, uint32_t frames)
{
    if (!stream_ || !interleaved || frames == 0)
        return false;

    std::lock_guard<std::mutex> lock(pending_mutex_);
    pending_.insert(pending_.end(), interleaved,
                      interleaved + frames * channels_);
    return true;
}

void PipeWireOutput::close()
{
    if (thread_loop_)
        pw_thread_loop_lock(thread_loop_);

    if (stream_) {
        pw_stream_destroy(stream_);
        stream_ = nullptr;
    }
    if (core_) {
        pw_core_disconnect(core_);
        core_ = nullptr;
    }
    if (context_) {
        pw_context_destroy(context_);
        context_ = nullptr;
    }

    if (thread_loop_) {
        pw_thread_loop_unlock(thread_loop_);
        pw_thread_loop_stop(thread_loop_);
        pw_thread_loop_destroy(thread_loop_);
        thread_loop_ = nullptr;
    }

    loop_ = nullptr;
    pending_.clear();
    streaming_ = false;
    pw_deinit();
}

AudioOutput *create_pipewire_output()
{
    return new PipeWireOutput();
}
