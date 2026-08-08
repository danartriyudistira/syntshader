#include "VideoDecoder.h"
#include <juce_audio_basics/juce_audio_basics.h>

VideoDecoder::VideoDecoder() {}
VideoDecoder::~VideoDecoder() { close(); }

bool VideoDecoder::open(const juce::String& filePath)
{
    close();

    if (!IsFFmpegLoaded())
        return false;

#ifdef _WIN32
    __try
    {
#endif
    if (avformat_open_input(&m_fmtCtx, filePath.toRawUTF8(), nullptr, nullptr) < 0)
        return false;

    if (avformat_find_stream_info(m_fmtCtx, nullptr) < 0)
    {
        close();
        return false;
    }

    if (!openStreams())
    {
        close();
        return false;
    }
#ifdef _WIN32
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
#endif

    m_isOpen = true;
    return true;
}

bool VideoDecoder::openStreams()
{
    m_audioStreamIdx = -1;
    m_videoStreamIdx = -1;

    for (unsigned int i = 0; i < m_fmtCtx->nb_streams; ++i)
    {
        AVCodecParameters* par = m_fmtCtx->streams[i]->codecpar;
        if (par->codec_type == AVMEDIA_TYPE_AUDIO && m_audioStreamIdx < 0)
            m_audioStreamIdx = (int)i;
        else if (par->codec_type == AVMEDIA_TYPE_VIDEO && m_videoStreamIdx < 0)
            m_videoStreamIdx = (int)i;
    }

    // Audio stream
    if (m_audioStreamIdx >= 0)
    {
        AVCodecParameters* par = m_fmtCtx->streams[m_audioStreamIdx]->codecpar;
        const AVCodec* codec = avcodec_find_decoder(par->codec_id);
        if (!codec) return false;

        m_audioCtx = avcodec_alloc_context3(codec);
        if (!m_audioCtx) return false;
        if (avcodec_parameters_to_context(m_audioCtx, par) < 0) return false;
        if (avcodec_open2(m_audioCtx, codec, nullptr) < 0) return false;

        m_audioInfo.sampleRate = m_audioCtx->sample_rate;
        m_audioInfo.channels = m_audioCtx->ch_layout.nb_channels;
        if (m_audioInfo.channels <= 0) m_audioInfo.channels = 2;

        AVRational& tb = m_fmtCtx->streams[m_audioStreamIdx]->time_base;
        m_audioTimeBase = av_q2d(tb);

        if (m_fmtCtx->streams[m_audioStreamIdx]->duration > 0)
            m_audioInfo.totalSamples = av_rescale_q(m_fmtCtx->streams[m_audioStreamIdx]->duration,
                tb, AVRational{1, m_audioInfo.sampleRate});
        else if (m_fmtCtx->duration > 0 && m_audioInfo.sampleRate > 0)
            m_audioInfo.totalSamples = (int64_t)((double)m_fmtCtx->duration / AV_TIME_BASE * m_audioInfo.sampleRate);
    }

    // Video stream
    if (m_videoStreamIdx >= 0)
    {
        AVCodecParameters* par = m_fmtCtx->streams[m_videoStreamIdx]->codecpar;
        const AVCodec* codec = avcodec_find_decoder(par->codec_id);
        if (!codec) return false;

        m_videoCtx = avcodec_alloc_context3(codec);
        if (!m_videoCtx) return false;
        if (avcodec_parameters_to_context(m_videoCtx, par) < 0) return false;
        if (avcodec_open2(m_videoCtx, codec, nullptr) < 0) return false;

        m_videoInfo.width = m_videoCtx->width;
        m_videoInfo.height = m_videoCtx->height;
        m_videoInfo.totalFrames = m_fmtCtx->streams[m_videoStreamIdx]->nb_frames;

        AVRational& tb = m_fmtCtx->streams[m_videoStreamIdx]->time_base;
        m_videoTimeBase = av_q2d(tb);

        double streamDur = 0.0;
        if (m_fmtCtx->streams[m_videoStreamIdx]->duration > 0)
            streamDur = (double)m_fmtCtx->streams[m_videoStreamIdx]->duration * m_videoTimeBase;
        else if (m_fmtCtx->duration > 0)
            streamDur = (double)m_fmtCtx->duration / (double)AV_TIME_BASE;

        if (m_videoInfo.totalFrames > 0 && streamDur > 0.0)
            m_videoInfo.fps = (double)m_videoInfo.totalFrames / streamDur;
        else if (m_fmtCtx->streams[m_videoStreamIdx]->avg_frame_rate.num > 0)
            m_videoInfo.fps = av_q2d(m_fmtCtx->streams[m_videoStreamIdx]->avg_frame_rate);
        else
            m_videoInfo.fps = 30.0;

        m_videoInfo.duration = streamDur;
        m_videoWidth = m_videoCtx->width;
        m_videoHeight = m_videoCtx->height;

        // RGB buffer
        int rgbSize = av_image_get_buffer_size(AV_PIX_FMT_RGB24, m_videoWidth, m_videoHeight, 1);
        m_rgbBuffer.resize((size_t)juce::jmax(1, rgbSize));
    }

    // Duration
    if (m_fmtCtx->duration > 0)
    {
        double d = (double)m_fmtCtx->duration / (double)AV_TIME_BASE;
        if (m_videoInfo.duration <= 0.0) m_videoInfo.duration = d;
    }

    return true;
}

void VideoDecoder::close()
{
    m_isOpen = false;

#ifdef _WIN32
    __try
    {
#endif
    if (m_audioCtx) { avcodec_free_context(&m_audioCtx); m_audioCtx = nullptr; }
    if (m_videoCtx) { avcodec_free_context(&m_videoCtx); m_videoCtx = nullptr; }
    if (m_fmtCtx)  { avformat_close_input(&m_fmtCtx); m_fmtCtx = nullptr; }
    if (m_swrCtx)  { swr_free(&m_swrCtx); m_swrCtx = nullptr; }
    if (m_swsCtx)  { sws_freeContext(m_swsCtx); m_swsCtx = nullptr; }
#ifdef _WIN32
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
#endif

    m_audioStreamIdx = -1;
    m_videoStreamIdx = -1;
    m_currentTime.store(0.0);
    m_frameReady.store(false);
}

int VideoDecoder::getAudioSampleRate() const
{
    return m_audioInfo.sampleRate > 0 ? m_audioInfo.sampleRate : 44100;
}

void VideoDecoder::seek(double timeSeconds)
{
    if (!m_isOpen) return;

    juce::ScopedLock lock(m_seekLock);

    int64_t seekTarget = (int64_t)(timeSeconds * AV_TIME_BASE);
    int ret = av_seek_frame(m_fmtCtx, -1, seekTarget, AVSEEK_FLAG_BACKWARD);
    if (ret < 0)
    {
        // Try seeking by stream
        if (m_videoStreamIdx >= 0)
        {
            int64_t pts = (int64_t)(timeSeconds / m_videoTimeBase);
            av_seek_frame(m_fmtCtx, m_videoStreamIdx, pts, AVSEEK_FLAG_BACKWARD);
        }
    }

    flushAudioDecoder();
    flushVideoDecoder();
    m_currentTime.store(timeSeconds);
    m_frameReady.store(false);
}

void VideoDecoder::seekAudio(double timeSeconds)
{
    if (!m_isOpen) return;
    m_currentTime.store(timeSeconds);
}

void VideoDecoder::flushAudioDecoder()
{
    if (m_audioCtx) avcodec_flush_buffers(m_audioCtx);
}

void VideoDecoder::flushVideoDecoder()
{
    if (m_videoCtx) avcodec_flush_buffers(m_videoCtx);
}

int VideoDecoder::decodeAudio(float* outBuffer, int maxSamples, double& outTime)
{
    if (!m_isOpen || m_audioStreamIdx < 0) return 0;

    juce::ScopedLock lock(m_seekLock);

    int totalWritten = 0;

    // Lazy init resampler
    if (!m_swrCtx)
    {
        AVChannelLayout outLayout;
        av_channel_layout_default(&outLayout, m_audioInfo.channels);
        swr_alloc_set_opts2(&m_swrCtx,
            &outLayout, AV_SAMPLE_FMT_FLT, m_audioInfo.sampleRate,
            &m_audioCtx->ch_layout, m_audioCtx->sample_fmt, m_audioCtx->sample_rate,
            0, nullptr);
        if (!m_swrCtx) return 0;
        swr_init(m_swrCtx);
    }

    while (totalWritten < maxSamples)
    {
        AVPacket* pkt = av_packet_alloc();
        if (!pkt) break;

        int ret = av_read_frame(m_fmtCtx, pkt);
        if (ret < 0)
        {
            av_packet_free(&pkt);
            // End of file or error
            if (ret == AVERROR_EOF) break;
            continue;
        }

        if (pkt->stream_index == m_audioStreamIdx)
        {
            int written = decodeAudioPacket(pkt, outBuffer + totalWritten, maxSamples - totalWritten, outTime);
            totalWritten += written;
            if (pkt->pts != AV_NOPTS_VALUE)
                outTime = (double)(pkt->pts - m_audioStartPTS) * m_audioTimeBase;
        }

        av_packet_free(&pkt);
    }

    return totalWritten;
}

int VideoDecoder::decodeAudioPacket(AVPacket* packet, float* outBuffer, int maxSamples, double& outTime)
{
    if (!m_audioCtx) return 0;

    int totalWritten = 0;

    if (avcodec_send_packet(m_audioCtx, packet) < 0)
        return 0;

    AVFrame* frame = av_frame_alloc();
    if (!frame) return 0;

    while (totalWritten < maxSamples)
    {
        int ret = avcodec_receive_frame(m_audioCtx, frame);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            break;
        if (ret < 0) break;

        if (m_audioStartPTS == AV_NOPTS_VALUE && frame->pts != AV_NOPTS_VALUE)
            m_audioStartPTS = frame->pts;

        int outSamples = frame->nb_samples;
        int remaining = maxSamples - totalWritten;

        // Resample if needed
        if (m_audioCtx->sample_rate != m_audioInfo.sampleRate ||
            m_audioCtx->sample_fmt != AV_SAMPLE_FMT_FLT)
        {
            int dstSamples = swr_get_out_samples(m_swrCtx, frame->nb_samples);
            size_t bufSize = (size_t)dstSamples * (size_t)m_audioInfo.channels * sizeof(float);
            if (m_audioResampleBuf.size() < bufSize)
                m_audioResampleBuf.resize(bufSize);

            uint8_t* dst[1] = { m_audioResampleBuf.data() };
            int converted = swr_convert(m_swrCtx, dst, dstSamples,
                (const uint8_t**)frame->data, frame->nb_samples);
            if (converted > 0)
            {
                int toCopy = juce::jmin(converted, remaining) * m_audioInfo.channels;
                juce::FloatVectorOperations::copy(outBuffer + totalWritten,
                    (float*)m_audioResampleBuf.data(), toCopy);
                totalWritten += toCopy;
            }
        }
        else
        {
            int toCopy = juce::jmin(outSamples, remaining) * m_audioInfo.channels;
            if (av_sample_fmt_is_planar(m_audioCtx->sample_fmt))
            {
                for (int ch = 0; ch < m_audioInfo.channels; ++ch)
                    juce::FloatVectorOperations::copy(
                        outBuffer + totalWritten + ch * (toCopy / m_audioInfo.channels),
                        (float*)frame->data[ch], toCopy / m_audioInfo.channels);
                totalWritten += toCopy;
            }
            else
            {
                juce::FloatVectorOperations::copy(outBuffer + totalWritten,
                    (float*)frame->data[0], toCopy);
                totalWritten += toCopy;
            }
        }

        av_frame_unref(frame);
    }

    av_frame_free(&frame);
    return totalWritten;
}

bool VideoDecoder::decodeVideoFrameAt(double timeSeconds)
{
    if (!m_isOpen || m_videoStreamIdx < 0) return false;

    juce::ScopedLock lock(m_seekLock);

    // Seek if time is too far from current (more than 0.5s off)
    double current = m_currentTime.load();
    if (timeSeconds < current - 0.5 || timeSeconds > current + 0.5)
    {
        int64_t ts = (int64_t)(timeSeconds / m_videoTimeBase);
        av_seek_frame(m_fmtCtx, m_videoStreamIdx, ts, AVSEEK_FLAG_BACKWARD);
        flushVideoDecoder();
    }
    m_currentTime.store(timeSeconds);

    // Lazy init scaler
    if (!m_swsCtx && m_videoWidth > 0 && m_videoHeight > 0)
    {
        m_swsCtx = sws_getContext(m_videoWidth, m_videoHeight, m_videoCtx->pix_fmt,
            m_videoWidth, m_videoHeight, AV_PIX_FMT_RGB24,
            SWS_BILINEAR, nullptr, nullptr, nullptr);
    }

    AVFrame* frame = av_frame_alloc();
    AVFrame* rgbFrame = av_frame_alloc();
    if (!frame || !rgbFrame)
    {
        if (frame) av_frame_free(&frame);
        if (rgbFrame) av_frame_free(&rgbFrame);
        return false;
    }

    int rgbBufSize = av_image_get_buffer_size(AV_PIX_FMT_RGB24, m_videoWidth, m_videoHeight, 1);
    if ((int)m_rgbBuffer.size() < rgbBufSize)
        m_rgbBuffer.resize((size_t)rgbBufSize);

    av_image_fill_arrays(rgbFrame->data, rgbFrame->linesize,
        m_rgbBuffer.data(), AV_PIX_FMT_RGB24, m_videoWidth, m_videoHeight, 1);

    bool gotFrame = false;
    AVPacket* pkt = av_packet_alloc();

    // Read packets until we get the right video frame
    while (!gotFrame && av_read_frame(m_fmtCtx, pkt) >= 0)
    {
        if (pkt->stream_index == m_videoStreamIdx)
        {
            if (avcodec_send_packet(m_videoCtx, pkt) == 0)
            {
                while (avcodec_receive_frame(m_videoCtx, frame) == 0)
                {
                    double frameTime = frame->pts * m_videoTimeBase;
                    if (frameTime >= timeSeconds - 0.1)
                    {
                        if (m_swsCtx)
                            sws_scale(m_swsCtx, frame->data, frame->linesize, 0,
                                m_videoHeight, rgbFrame->data, rgbFrame->linesize);

                        std::lock_guard<std::mutex> lock(m_frameMutex);
                        gotFrame = true;
                        break;
                    }
                    av_frame_unref(frame);
                }
            }
        }
        av_packet_unref(pkt);
    }

    av_packet_free(&pkt);
    av_frame_free(&frame);
    av_frame_free(&rgbFrame);

    m_frameReady.store(gotFrame);
    return gotFrame;
}

bool VideoDecoder::isFrameReady() const
{
    return m_frameReady.load();
}

void VideoDecoder::getFrameRGB(uint8_t* outRGB, int& outWidth, int& outHeight)
{
    std::lock_guard<std::mutex> lock(m_frameMutex);
    outWidth = m_videoWidth;
    outHeight = m_videoHeight;
    if (m_rgbBuffer.size() > 0)
    {
        int size = outWidth * outHeight * 3;
        juce::juce_wchar c;
        memcpy(outRGB, m_rgbBuffer.data(), (size_t)juce::jmin(size, (int)m_rgbBuffer.size()));
    }
}

void VideoDecoder::lockFrame(const uint8_t** data, int& w, int& h, int& stride)
{
    m_frameMutex.lock();
    *data = m_rgbBuffer.data();
    w = m_videoWidth;
    h = m_videoHeight;
    stride = m_videoWidth * 3;
}

void VideoDecoder::unlockFrame()
{
    m_frameMutex.unlock();
}
