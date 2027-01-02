// The phone's loudspeakers: a low-latency AAudio stream that asks the mixer for the next few milliseconds.
#pragma once
#include <aaudio/AAudio.h>

#include <atomic>

#include "audio/mixer.h"
#include "core/util.h"

class Speaker {
  public:
    explicit Speaker(audio::Mixer& m) : mixer_(m) {}
    ~Speaker() { stop(); }
    void start(double now) {
        want_ = true;
        if (!stream_) open(now);
    }
    void stop() {
        want_ = false;
        close();
    }
    // Once per frame: headphones came or went, the stream has to be opened anew.
    void keep(double now) {
        if (lost_.exchange(false)) close(), retry_ = now + 0.05;
        if (want_ && !stream_ && now > retry_) open(now);
        if (!stream_) return;
        // a click means the buffer is too short
        int32_t x = AAudioStream_getXRunCount(stream_);
        if (x > runs_) {
            runs_ = x;
            int32_t size = AAudioStream_getBufferSizeInFrames(stream_), burst = AAudioStream_getFramesPerBurst(stream_);
            if (size + burst <= AAudioStream_getBufferCapacityInFrames(stream_)) AAudioStream_setBufferSizeInFrames(stream_, size + burst);
        }
    }

  private:
    void open(double now) {
        retry_ = now + 1;
        AAudioStreamBuilder* b = nullptr;
        if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
        AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
        AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
        AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
        AAudioStreamBuilder_setChannelCount(b, 2);
        AAudioStreamBuilder_setSampleRate(b, audio::RATE);
        AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
        AAudioStreamBuilder_setContentType(b, AAUDIO_CONTENT_TYPE_SONIFICATION);
        AAudioStreamBuilder_setDataCallback(b, [](AAudioStream*, void* u, void* out, int32_t n) {
            static_cast<Speaker*>(u)->mixer_.render(static_cast<float*>(out), n);
            return aaudio_data_callback_result_t(AAUDIO_CALLBACK_RESULT_CONTINUE);
        }, this);
        AAudioStreamBuilder_setErrorCallback(b, [](AAudioStream*, void* u, aaudio_result_t) { static_cast<Speaker*>(u)->lost_ = true; }, this);
        aaudio_result_t r = AAudioStreamBuilder_openStream(b, &stream_);
        AAudioStreamBuilder_delete(b);
        if (r != AAUDIO_OK) { stream_ = nullptr; logf("sound: %s", AAudio_convertResultToText(r)); return; }
        AAudioStream_setBufferSizeInFrames(stream_, AAudioStream_getFramesPerBurst(stream_) * 2);
        runs_ = 0;
        r = AAudioStream_requestStart(stream_);
        if (r != AAUDIO_OK) { logf("sound: %s", AAudio_convertResultToText(r)); close(); }
        else logf("sound: %d Hz, burst %d", AAudioStream_getSampleRate(stream_), AAudioStream_getFramesPerBurst(stream_));
    }
    void close() {
        if (!stream_) return;
        AAudioStream_requestStop(stream_);
        AAudioStream_close(stream_);
        stream_ = nullptr;
    }
    audio::Mixer& mixer_;
    AAudioStream* stream_ = nullptr;
    std::atomic<bool> lost_{false};
    bool want_ = false;
    double retry_ = 0;
    int32_t runs_ = 0;
};
