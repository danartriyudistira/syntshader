#include "FFmpegLoader.h"

#ifdef FFMPEG_DYNAMIC

static HMODULE hAvformat  = nullptr;
static HMODULE hAvcodec   = nullptr;
static HMODULE hAvutil    = nullptr;
static HMODULE hSwr       = nullptr;
static HMODULE hSws       = nullptr;

static void* GetProc(HMODULE h, const char* name) {
    return h ? (void*)GetProcAddress(h, name) : nullptr;
}

#define LOAD(h, fn) pfn_##fn = (PFN_##fn)GetProc(h, #fn)

PFN_avformat_open_input      pfn_avformat_open_input = nullptr;
PFN_avformat_find_stream_info pfn_avformat_find_stream_info = nullptr;
PFN_avformat_close_input     pfn_avformat_close_input = nullptr;
PFN_av_read_frame            pfn_av_read_frame = nullptr;
PFN_av_seek_frame            pfn_av_seek_frame = nullptr;

PFN_avcodec_find_decoder          pfn_avcodec_find_decoder = nullptr;
PFN_avcodec_alloc_context3        pfn_avcodec_alloc_context3 = nullptr;
PFN_avcodec_free_context          pfn_avcodec_free_context = nullptr;
PFN_avcodec_parameters_to_context pfn_avcodec_parameters_to_context = nullptr;
PFN_avcodec_open2                 pfn_avcodec_open2 = nullptr;
PFN_avcodec_flush_buffers         pfn_avcodec_flush_buffers = nullptr;
PFN_avcodec_send_packet           pfn_avcodec_send_packet = nullptr;
PFN_avcodec_receive_frame         pfn_avcodec_receive_frame = nullptr;

PFN_av_packet_alloc           pfn_av_packet_alloc = nullptr;
PFN_av_packet_free            pfn_av_packet_free = nullptr;
PFN_av_packet_unref           pfn_av_packet_unref = nullptr;
PFN_av_frame_alloc            pfn_av_frame_alloc = nullptr;
PFN_av_frame_free             pfn_av_frame_free = nullptr;
PFN_av_frame_unref            pfn_av_frame_unref = nullptr;
PFN_av_image_fill_arrays      pfn_av_image_fill_arrays = nullptr;
PFN_av_image_get_buffer_size  pfn_av_image_get_buffer_size = nullptr;
PFN_av_channel_layout_default  pfn_av_channel_layout_default = nullptr;
PFN_av_q2d                    pfn_av_q2d = nullptr;
PFN_av_rescale_q              pfn_av_rescale_q = nullptr;
PFN_av_sample_fmt_is_planar   pfn_av_sample_fmt_is_planar = nullptr;

PFN_swr_alloc_set_opts2  pfn_swr_alloc_set_opts2 = nullptr;
PFN_swr_init             pfn_swr_init = nullptr;
PFN_swr_convert          pfn_swr_convert = nullptr;
PFN_swr_free             pfn_swr_free = nullptr;
PFN_swr_get_out_samples  pfn_swr_get_out_samples = nullptr;

PFN_sws_getContext   pfn_sws_getContext = nullptr;
PFN_sws_scale        pfn_sws_scale = nullptr;
PFN_sws_freeContext  pfn_sws_freeContext = nullptr;

bool LoadFFmpegFromDir(const wchar_t* pluginDir)
{
    if (pfn_avformat_open_input)
        return true;

    wchar_t path[MAX_PATH];

    swprintf_s(path, MAX_PATH, L"%s\\avutil-61.dll", pluginDir);
    hAvutil = LoadLibraryW(path);

    swprintf_s(path, MAX_PATH, L"%s\\swresample-7.dll", pluginDir);
    hSwr = LoadLibraryW(path);

    swprintf_s(path, MAX_PATH, L"%s\\swscale-10.dll", pluginDir);
    hSws = LoadLibraryW(path);

    swprintf_s(path, MAX_PATH, L"%s\\avcodec-63.dll", pluginDir);
    hAvcodec = LoadLibraryW(path);

    swprintf_s(path, MAX_PATH, L"%s\\avformat-63.dll", pluginDir);
    hAvformat = LoadLibraryW(path);

    if (!hAvformat || !hAvcodec || !hAvutil || !hSwr || !hSws)
        return false;

    LOAD(hAvformat,  avformat_open_input);
    LOAD(hAvformat,  avformat_find_stream_info);
    LOAD(hAvformat,  avformat_close_input);
    LOAD(hAvformat,  av_read_frame);
    LOAD(hAvformat,  av_seek_frame);

    LOAD(hAvcodec,   avcodec_find_decoder);
    LOAD(hAvcodec,   avcodec_alloc_context3);
    LOAD(hAvcodec,   avcodec_free_context);
    LOAD(hAvcodec,   avcodec_parameters_to_context);
    LOAD(hAvcodec,   avcodec_open2);
    LOAD(hAvcodec,   avcodec_flush_buffers);
    LOAD(hAvcodec,   avcodec_send_packet);
    LOAD(hAvcodec,   avcodec_receive_frame);

    LOAD(hAvutil,    av_packet_alloc);
    LOAD(hAvutil,    av_packet_free);
    LOAD(hAvutil,    av_packet_unref);
    LOAD(hAvutil,    av_frame_alloc);
    LOAD(hAvutil,    av_frame_free);
    LOAD(hAvutil,    av_frame_unref);
    LOAD(hAvutil,    av_image_fill_arrays);
    LOAD(hAvutil,    av_image_get_buffer_size);
    LOAD(hAvutil,    av_channel_layout_default);
    LOAD(hAvutil,    av_q2d);
    LOAD(hAvutil,    av_rescale_q);
    LOAD(hAvutil,    av_sample_fmt_is_planar);

    LOAD(hSwr,       swr_alloc_set_opts2);
    LOAD(hSwr,       swr_init);
    LOAD(hSwr,       swr_convert);
    LOAD(hSwr,       swr_free);
    LOAD(hSwr,       swr_get_out_samples);

    LOAD(hSws,       sws_getContext);
    LOAD(hSws,       sws_scale);
    LOAD(hSws,       sws_freeContext);

    return true;
}

bool IsFFmpegLoaded()
{
    return pfn_avformat_open_input != nullptr;
}

void UnloadFFmpeg()
{
    if (hAvformat)  { FreeLibrary(hAvformat);  hAvformat = nullptr; }
    if (hAvcodec)   { FreeLibrary(hAvcodec);   hAvcodec = nullptr; }
    if (hAvutil)    { FreeLibrary(hAvutil);    hAvutil = nullptr; }
    if (hSwr)       { FreeLibrary(hSwr);       hSwr = nullptr; }
    if (hSws)       { FreeLibrary(hSws);       hSws = nullptr; }
    pfn_avformat_open_input = nullptr;
}

#endif
