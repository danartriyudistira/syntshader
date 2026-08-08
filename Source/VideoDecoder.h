#pragma once

#ifdef FFMPEG_DYNAMIC
    #include "FFmpegLoader.h"
#else
    #ifdef _WIN32
        #pragma warning(push)
        #pragma warning(disable: 4244 4267)
    #endif
    extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
    #include <libavutil/avutil.h>
    #include <libavutil/imgutils.h>
    #include <libswscale/swscale.h>
    #include <libswresample/swresample.h>
    }
    #ifdef _WIN32
        #pragma warning(pop)
    #endif
#endif

#include <juce_core/juce_core.h>
#include <vector>
#include <atomic>
#include <mutex>

struct VideoInfo
{
    int width = 0;
    int height = 0;
    double fps = 0.0;
    double duration = 0.0;
    int64_t totalFrames = 0;
};

struct AudioInfo
{
    int sampleRate = 0;
    int channels = 0;
    int64_t totalSamples = 0;
};

class VideoDecoder
{
public:
    VideoDecoder();
    ~VideoDecoder();

    bool open(const juce::String& filePath);
    void close();
    bool isOpen() const { return m_isOpen; }

    const VideoInfo& getVideoInfo() const { return m_videoInfo; }
    const AudioInfo& getAudioInfo() const { return m_audioInfo; }

    int getAudioSampleRate() const;

    int decodeAudio(float* outBuffer, int maxSamples, double& outTime);
    bool decodeVideoFrameAt(double timeSeconds);
    bool isFrameReady() const;
    void getFrameRGB(uint8_t* outRGB, int& outWidth, int& outHeight);
    void lockFrame(const uint8_t** data, int& w, int& h, int& stride);
    void unlockFrame();

    void seek(double timeSeconds);
    void seekAudio(double timeSeconds);
    double getCurrentTime() const { return m_currentTime.load(); }

private:
    bool openStreams();
    void flushAudioDecoder();
    void flushVideoDecoder();
    int decodeAudioPacket(AVPacket* packet, float* outBuffer, int maxSamples, double& outTime);

    AVFormatContext* m_fmtCtx = nullptr;
    AVCodecContext* m_audioCtx = nullptr;
    AVCodecContext* m_videoCtx = nullptr;
    SwrContext* m_swrCtx = nullptr;
    SwsContext* m_swsCtx = nullptr;

    int m_audioStreamIdx = -1;
    int m_videoStreamIdx = -1;
    double m_audioTimeBase = 0.0;
    double m_videoTimeBase = 0.0;
    juce::int64 m_audioStartPTS = AV_NOPTS_VALUE;

    VideoInfo m_videoInfo;
    AudioInfo m_audioInfo;
    bool m_isOpen = false;

    std::atomic<double> m_currentTime{0.0};

    std::vector<uint8_t> m_rgbBuffer;
    int m_videoWidth = 0;
    int m_videoHeight = 0;
    std::atomic<bool> m_frameReady{false};
    std::mutex m_frameMutex;

    std::vector<uint8_t> m_audioResampleBuf;

    juce::CriticalSection m_seekLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoDecoder)
};
