#include "output.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <spa/param/props.h>
#include <spa/utils/defs.h>
#include <spa/utils/hook.h>

#include <cstdio>
#include <cstring>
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

    void shutdown_pw();

    pw_loop *loop_ = nullptr;
    pw_context *context_ = nullptr;
    pw_core *core_ = nullptr;
    pw_stream *stream_ = nullptr;
    pw_thread_loop *thread_loop_ = nullptr;
    spa_hook listener_{};
    bool pw_ready_ = false;

    int sample_rate_ = 48000;
    int channels_ = 2;
    std::mutex pending_mutex_;
    std::vector<float> pending_;
};

void PipeWireOutput::on_state_changed(void *userdata, enum pw_stream_state,
                                      enum pw_stream_state state, const char *)
{
    (void)userdata;
    (void)state;
}

void PipeWireOutput::on_process(void *userdata)
{
    auto *self = static_cast<PipeWireOutput *>(userdata);
    struct pw_buffer *b = pw_stream_dequeue_buffer(self->stream_);
    if (!b)
        return;

    struct spa_buffer *buf = b->buffer;
    if (!buf || !buf->datas[0].data || !buf->datas[0].chunk)
        return;

    float *dst = static_cast<float *>(buf->datas[0].data);
    uint32_t ch = static_cast<uint32_t>(self->channels_);
    uint32_t max_frames = buf->datas[0].maxsize / (sizeof(float) * ch);

    std::lock_guard<std::mutex> lock(self->pending_mutex_);
    uint32_t frames = max_frames;
    uint32_t need = frames * ch;
    if (self->pending_.size() < need) {
        uint32_t avail = static_cast<uint32_t>(self->pending_.size() / ch);
        frames = avail;
        need = frames * ch;
    }

    if (frames > 0) {
        std::memcpy(dst, self->pending_.data(), need * sizeof(float));
        self->pending_.erase(self->pending_.begin(),
                             self->pending_.begin() + need);
    } else {
        std::memset(dst, 0, max_frames * ch * sizeof(float));
        frames = max_frames;
    }

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = ch * static_cast<uint32_t>(sizeof(float));
    buf->datas[0].chunk->size = frames * ch * sizeof(float);
    pw_stream_queue_buffer(self->stream_, b);
}

void PipeWireOutput::shutdown_pw()
{
    if (thread_loop_)
        pw_thread_loop_lock(thread_loop_);

    if (stream_) {
        spa_hook_remove(&listener_);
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

    if (pw_ready_) {
        pw_deinit();
        pw_ready_ = false;
    }
}

bool PipeWireOutput::open(const OutputConfig &cfg)
{
    shutdown_pw();

    sample_rate_ = cfg.sample_rate > 0 ? cfg.sample_rate : 48000;
    channels_ = cfg.channels > 0 ? cfg.channels : 2;

    pw_init(nullptr, nullptr);
    pw_ready_ = true;

    thread_loop_ = pw_thread_loop_new("vita2mic-pw", nullptr);
    if (!thread_loop_)
        return false;

    loop_ = pw_thread_loop_get_loop(thread_loop_);
    pw_thread_loop_start(thread_loop_);
    pw_thread_loop_lock(thread_loop_);

    context_ = pw_context_new(loop_, nullptr, 0);
    if (!context_) {
        pw_thread_loop_unlock(thread_loop_);
        shutdown_pw();
        return false;
    }

    core_ = pw_context_connect(context_, nullptr, 0);
    if (!core_) {
        pw_thread_loop_unlock(thread_loop_);
        shutdown_pw();
        return false;
    }

    char rate_str[16];
    char ch_str[8];
    std::snprintf(rate_str, sizeof(rate_str), "%d", sample_rate_);
    std::snprintf(ch_str, sizeof(ch_str), "%d", channels_);

    struct pw_properties *props = pw_properties_new(
            PW_KEY_MEDIA_TYPE, "Audio",
            PW_KEY_MEDIA_CLASS, "Audio/Source",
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
        shutdown_pw();
        return false;
    }

    uint8_t pod_buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(pod_buffer, sizeof(pod_buffer));
    struct spa_audio_info_raw info = SPA_AUDIO_INFO_RAW_INIT(
        .format = SPA_AUDIO_FORMAT_F32,
        .flags = 0,
        .rate = static_cast<uint32_t>(sample_rate_),
        .channels = static_cast<uint32_t>(channels_));
    const struct spa_pod *params[1];
    params[0] = spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat, &info);

    static const pw_stream_events events = {
        PW_VERSION_STREAM_EVENTS,
        .state_changed = on_state_changed,
        .process = on_process,
    };

    pw_stream_add_listener(stream_, &listener_, &events, this);

    if (pw_stream_connect(stream_, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                          static_cast<pw_stream_flags>(
                              PW_STREAM_FLAG_AUTOCONNECT |
                              PW_STREAM_FLAG_MAP_BUFFERS),
                          params, 1) < 0) {
        pw_thread_loop_unlock(thread_loop_);
        shutdown_pw();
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
    shutdown_pw();
}

AudioOutput *create_pipewire_output()
{
    return new PipeWireOutput();
}
