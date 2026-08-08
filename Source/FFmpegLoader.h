#pragma once

#ifdef FFMPEG_DYNAMIC
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>

    extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
    #include <libavutil/avutil.h>
    #include <libavutil/imgutils.h>
    #include <libswscale/swscale.h>
    #include <libswresample/swresample.h>
    }

    bool LoadFFmpegFromDir(const wchar_t* pluginDir);
    void UnloadFFmpeg();
    bool IsFFmpegLoaded();

    // --- avformat ---
    #define avformat_open_input      (*pfn_avformat_open_input)
    #define avformat_find_stream_info (*pfn_avformat_find_stream_info)
    #define avformat_close_input     (*pfn_avformat_close_input)
    #define av_read_frame            (*pfn_av_read_frame)
    #define av_seek_frame            (*pfn_av_seek_frame)

    // --- avcodec ---
    #define avcodec_find_decoder          (*pfn_avcodec_find_decoder)
    #define avcodec_alloc_context3        (*pfn_avcodec_alloc_context3)
    #define avcodec_free_context          (*pfn_avcodec_free_context)
    #define avcodec_parameters_to_context (*pfn_avcodec_parameters_to_context)
    #define avcodec_open2                 (*pfn_avcodec_open2)
    #define avcodec_flush_buffers         (*pfn_avcodec_flush_buffers)
    #define avcodec_send_packet           (*pfn_avcodec_send_packet)
    #define avcodec_receive_frame         (*pfn_avcodec_receive_frame)

    // --- avutil ---
    #define av_packet_alloc           (*pfn_av_packet_alloc)
    #define av_packet_free            (*pfn_av_packet_free)
    #define av_packet_unref           (*pfn_av_packet_unref)
    #define av_frame_alloc            (*pfn_av_frame_alloc)
    #define av_frame_free             (*pfn_av_frame_free)
    #define av_frame_unref            (*pfn_av_frame_unref)
    #define av_image_fill_arrays      (*pfn_av_image_fill_arrays)
    #define av_image_get_buffer_size  (*pfn_av_image_get_buffer_size)
    #define av_channel_layout_default  (*pfn_av_channel_layout_default)
    #define av_q2d                    (*pfn_av_q2d)
    #define av_rescale_q              (*pfn_av_rescale_q)
    #define av_sample_fmt_is_planar   (*pfn_av_sample_fmt_is_planar)

    // --- swresample ---
    #define swr_alloc_set_opts2  (*pfn_swr_alloc_set_opts2)
    #define swr_init             (*pfn_swr_init)
    #define swr_convert          (*pfn_swr_convert)
    #define swr_free             (*pfn_swr_free)
    #define swr_get_out_samples  (*pfn_swr_get_out_samples)

    // --- swscale ---
    #define sws_getContext   (*pfn_sws_getContext)
    #define sws_scale        (*pfn_sws_scale)
    #define sws_freeContext  (*pfn_sws_freeContext)

    // Typedefs & pointers
    typedef int (*PFN_avformat_open_input)(AVFormatContext**, const char*, const AVInputFormat*, AVDictionary**);
    typedef int (*PFN_avformat_find_stream_info)(AVFormatContext*, AVDictionary**);
    typedef void (*PFN_avformat_close_input)(AVFormatContext**);
    typedef int (*PFN_av_read_frame)(AVFormatContext*, AVPacket*);
    typedef int (*PFN_av_seek_frame)(AVFormatContext*, int, int64_t, int);

    typedef const AVCodec* (*PFN_avcodec_find_decoder)(enum AVCodecID);
    typedef AVCodecContext* (*PFN_avcodec_alloc_context3)(const AVCodec*);
    typedef void (*PFN_avcodec_free_context)(AVCodecContext**);
    typedef int (*PFN_avcodec_parameters_to_context)(AVCodecContext*, const AVCodecParameters*);
    typedef int (*PFN_avcodec_open2)(AVCodecContext*, const AVCodec*, AVDictionary**);
    typedef void (*PFN_avcodec_flush_buffers)(AVCodecContext*);
    typedef int (*PFN_avcodec_send_packet)(AVCodecContext*, const AVPacket*);
    typedef int (*PFN_avcodec_receive_frame)(AVCodecContext*, AVFrame*);

    typedef AVPacket* (*PFN_av_packet_alloc)(void);
    typedef void (*PFN_av_packet_free)(AVPacket**);
    typedef void (*PFN_av_packet_unref)(AVPacket*);
    typedef AVFrame* (*PFN_av_frame_alloc)(void);
    typedef void (*PFN_av_frame_free)(AVFrame**);
    typedef void (*PFN_av_frame_unref)(AVFrame*);
    typedef int (*PFN_av_image_fill_arrays)(uint8_t**, int*, const uint8_t*, enum AVPixelFormat, int, int, int);
    typedef int (*PFN_av_image_get_buffer_size)(enum AVPixelFormat, int, int, int);
    typedef int (*PFN_av_channel_layout_default)(AVChannelLayout*, int);
    typedef double (*PFN_av_q2d)(AVRational);
    typedef int64_t (*PFN_av_rescale_q)(int64_t, AVRational, AVRational);
    typedef int (*PFN_av_sample_fmt_is_planar)(enum AVSampleFormat);

    typedef int (*PFN_swr_alloc_set_opts2)(SwrContext**, const AVChannelLayout*, enum AVSampleFormat, int, const AVChannelLayout*, enum AVSampleFormat, int, int, void*);
    typedef int (*PFN_swr_init)(SwrContext*);
    typedef int (*PFN_swr_convert)(SwrContext*, uint8_t**, int, const uint8_t**, int);
    typedef void (*PFN_swr_free)(SwrContext**);
    typedef int (*PFN_swr_get_out_samples)(SwrContext*, int);

    typedef SwsContext* (*PFN_sws_getContext)(int, int, enum AVPixelFormat, int, int, enum AVPixelFormat, int, SwsFilter*, SwsFilter*, const double*);
    typedef int (*PFN_sws_scale)(SwsContext*, const uint8_t* const*, const int*, int, int, uint8_t* const*, const int*);
    typedef void (*PFN_sws_freeContext)(SwsContext*);

    extern PFN_avformat_open_input      pfn_avformat_open_input;
    extern PFN_avformat_find_stream_info pfn_avformat_find_stream_info;
    extern PFN_avformat_close_input     pfn_avformat_close_input;
    extern PFN_av_read_frame            pfn_av_read_frame;
    extern PFN_av_seek_frame            pfn_av_seek_frame;

    extern PFN_avcodec_find_decoder          pfn_avcodec_find_decoder;
    extern PFN_avcodec_alloc_context3        pfn_avcodec_alloc_context3;
    extern PFN_avcodec_free_context          pfn_avcodec_free_context;
    extern PFN_avcodec_parameters_to_context pfn_avcodec_parameters_to_context;
    extern PFN_avcodec_open2                 pfn_avcodec_open2;
    extern PFN_avcodec_flush_buffers         pfn_avcodec_flush_buffers;
    extern PFN_avcodec_send_packet           pfn_avcodec_send_packet;
    extern PFN_avcodec_receive_frame         pfn_avcodec_receive_frame;

    extern PFN_av_packet_alloc           pfn_av_packet_alloc;
    extern PFN_av_packet_free            pfn_av_packet_free;
    extern PFN_av_packet_unref           pfn_av_packet_unref;
    extern PFN_av_frame_alloc            pfn_av_frame_alloc;
    extern PFN_av_frame_free             pfn_av_frame_free;
    extern PFN_av_frame_unref            pfn_av_frame_unref;
    extern PFN_av_image_fill_arrays      pfn_av_image_fill_arrays;
    extern PFN_av_image_get_buffer_size  pfn_av_image_get_buffer_size;
    extern PFN_av_channel_layout_default  pfn_av_channel_layout_default;
    extern PFN_av_q2d                    pfn_av_q2d;
    extern PFN_av_rescale_q              pfn_av_rescale_q;
    extern PFN_av_sample_fmt_is_planar   pfn_av_sample_fmt_is_planar;

    extern PFN_swr_alloc_set_opts2  pfn_swr_alloc_set_opts2;
    extern PFN_swr_init             pfn_swr_init;
    extern PFN_swr_convert          pfn_swr_convert;
    extern PFN_swr_free             pfn_swr_free;
    extern PFN_swr_get_out_samples  pfn_swr_get_out_samples;

    extern PFN_sws_getContext   pfn_sws_getContext;
    extern PFN_sws_scale        pfn_sws_scale;
    extern PFN_sws_freeContext  pfn_sws_freeContext;

#else
    // Static linking: include FFmpeg normally
    extern "C" {
    #include <libavformat/avformat.h>
    #include <libavcodec/avcodec.h>
    #include <libavutil/avutil.h>
    #include <libavutil/imgutils.h>
    #include <libswscale/swscale.h>
    #include <libswresample/swresample.h>
    }
#endif
