/* wifi_voice_chat.cpp: the Wi-Fi voice chat's game side: the vchat library's event callback, the
 * session's start, peer sync and stop, and the microphone / sound-stream pair that carries the
 * audio. */
#include "game/wifi/wifi_voice_chat.hpp"

#include <dwc.h>
#include <nitro/types.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/os/common/thread.h>
#include <nitro/os/common/tick.h>
#include <nitro/spi/ARM9/mic.h>
#include <nitro/spi/ARM9/pm.h>
#include <nnsys/snd/stream.h>
#include <vct.h>

#include "game/wifi/Wifisystem.hpp"

// --------------------
// CONSTANTS
// --------------------

/* One vchat audio frame of 16-bit samples: VCT_AUDIO_FRAME_LENGTH ms at VCT_AUDIO_FRAME_RATE Hz */
#define VCHAT_FRAME_BYTES (VCT_AUDIO_FRAME_LENGTH * VCT_AUDIO_FRAME_RATE / 1000 * 2)
/* the microphone samples into two frames in turn (wifi_audio_stream_setup's s_mic_param.size) */
#define VCHAT_MIC_BUFFER_SIZE (2 * VCHAT_FRAME_BYTES)
/* the sound stream's sample timer: VCT_AUDIO_FRAME_RATE in NitroSystem stream timer units. It comes
 * to 65, which plays at about 8056 Hz. */
#define VCHAT_STREAM_TIMER (NNS_SND_STRM_TIMER_CLOCK / VCT_AUDIO_FRAME_RATE)
/* the microphone samples at the stream's own rate: the stream channel's timer (VCHAT_STREAM_TIMER x
 * 32 sound timer clocks, NNS_SndStrmSetup) in ARM7 cycles */
#define VCHAT_MIC_SAMPLING_RATE (VCHAT_STREAM_TIMER * 32 * (HW_CPU_CLOCK_ARM7 / SND_TIMER_CLOCK))

#define VCHAT_STREAM_CHANNEL 7 /* the sound channel the mix plays on */
#define VCHAT_SEND_DELAY 60    /* stream periods before the microphone's sound is sent */

// --------------------
// DATA
// --------------------

static u32 s_unk_02190450;       /* never read or written */
static u32 s_peer_mask;          /* bit i: DWC AID i is one of the voice chat's peers */
static u32 s_unk_02190454;       /* never read or written */
static MICAutoParam s_mic_param; /* the microphone's auto sampling into s_mic_buffer */
static VCTSession
    s_peers[VCT_MAX_CONFERENCE_CLIENT - 1]; /* VCT_Init's peer pool: the conference's others */
static NNSSndStrm s_stream;                 /* the sound stream that plays the mix */
static BOOL s_unk_02183128 = TRUE;          /* never read or written */
static BOOL s_mic_start_pending = TRUE;     /* the stream callback starts the microphone once */

// --------------------
// FUNCTIONS
// --------------------

/* The vchat library's events: a conference peer joined (open its stream) or left, or
 * its session was aborted (close the stream and free the session). */
void wifi_vchat_event_callback(u8 aid, VCTEvent event, VCTSession *session, void *userData)
{
    switch (event) {
    case VCT_EVENT_DISCONNECTED:
        VCT_StopStreaming(session);
        VCT_DeleteSession(session);
        break;
    case VCT_EVENT_CONNECTED:
        VCT_StartStreaming(session);
        break;
    case VCT_EVENT_ABORT:
        VCT_StopStreaming(session);
        VCT_DeleteSession(session);
        break;
    }
}

/* Defined below; the session start passes them to the audio setup. */
void wifi_mic_sampling_callback(MICResult result, void *arg);
void wifi_vchat_stream_callback(NNSSndStrmCallbackStatus status, int channels, void *buffers[],
                                u32 length, NNSSndStrmFormat format, void *mic_buffer);
void wifi_audio_stream_setup(NNSSndStrmCallback callback, void *mic_buffer, u32 msec);

static BOOL s_mic_late; /* the microphone's last sample was outside this period; nothing reads it */
static u8
    s_mic_buffer[VCHAT_MIC_BUFFER_SIZE] ATTRIBUTE_ALIGN(32); /* the microphone's double buffer */
static u8 s_stream_buffer[6 * VCHAT_FRAME_BYTES] ATTRIBUTE_ALIGN(
    32); /* the sound stream's buffer; only its first two frames are used */
static u8 s_vchat_work[VCT_AUDIO_BUFFER_SIZE * VCT_MAX_AUDIO_BUFFER_COUNT] ATTRIBUTE_ALIGN(
    32); /* VCT_Init's encoded-audio work area */

/* Start the voice chat: the vchat session (three peers, our AID, the event callback,
 * the work area), the audio stream and its start; -1 when VCT_Init fails. */
int wifi_vchat_session_start(void)
{
    VCTConfig config;

    config.mode = VCT_MODE_CONFERENCE;
    config.session = s_peers;
    config.numSession = ARRAY_COUNT(s_peers);
    config.aid = DWC_GetMyAID();
    config.callback = wifi_vchat_event_callback;
    config.userData = NULL;
    config.audioBuffer = s_vchat_work;
    config.audioBufferSize = sizeof(s_vchat_work);
    wifi_audio_stream_setup(wifi_vchat_stream_callback, s_mic_buffer, VCT_AUDIO_FRAME_LENGTH);
    wifi_vchat_send_countdown = VCHAT_SEND_DELAY;
    if (VCT_Init(&config) == 0)
        return -1;
    VCT_SetCodec(VCT_CODEC_3BIT_ADPCM);
    wifi_audio_stream_start();
    s_peer_mask = 0;
    return 0;
}

/* Add the DWC connection's new AIDs as voice-chat peers and remove the ones that left. */
void wifi_vchat_peer_sync(void)
{
    u32 connected = DWC_GetAIDBitmap();
    int aid;

    for (aid = 0; aid < WIFI_PLAYERS; aid++) {
        if (aid == DWC_GetMyAID())
            continue;
        if (connected & (1 << aid)) {
            if (s_peer_mask & (1 << aid))
                continue;
            if (VCT_AddConferenceClient(aid) != 0)
                continue;
            s_peer_mask |= 1 << aid;
        } else {
            if (!(s_peer_mask & (1 << aid)))
                continue;
            if (VCT_RemoveConferenceClient(aid) != 0)
                continue;
            s_peer_mask &= ~(1 << aid);
        }
    }
}

/* Stop the voice chat: the stream, the audio, then the vchat session. */
void wifi_vchat_session_stop(void)
{
    wifi_audio_stream_stop();
    wifi_audio_free();
    VCT_Cleanup();
}

/* The microphone's auto-sampling callback: nothing. */
void wifi_mic_sampling_callback(MICResult result, void *arg)
{
}

/* The sound stream's callback, once per period: silence at setup; then start the microphone (the
 * first period), mix the peers' streams into the channel, send the microphone's half of the buffer
 * that is not being written (after the start countdown), and flush the caches. */
void wifi_vchat_stream_callback(NNSSndStrmCallbackStatus status, int channels, void *buffers[],
                                u32 length, NNSSndStrmFormat format, void *mic_buffer)
{
    u32 i;
    u8 *mic = (u8 *)mic_buffer;

    if (status == NNS_SND_STRM_CALLBACK_SETUP) {
        for (i = 0; i < channels; i++)
            MI_CpuFill8(buffers[i], 0, length);
        return;
    }
    if (s_mic_start_pending) {
        MIC_StartAutoSamplingAsync(&s_mic_param, wifi_mic_sampling_callback, NULL);
        s_mic_start_pending = FALSE;
    }
    OS_GetTick(); /* the result is not used */
    if ((u32)((u8 *)MIC_GetLastSamplingAddress() - mic) < length) {
        s_mic_late = FALSE;
        mic += length;
    } else {
        s_mic_late = TRUE;
    }
    VCT_ReceiveAudio(buffers[0], length, NULL);
    if (wifi_vchat_send_countdown > 0)
        wifi_vchat_send_countdown--;
    else
        VCT_SendAudio(mic, length);
    for (i = 0; i < channels; i++)
        DC_FlushRange(buffers[i], length);
    DC_InvalidateRange(mic, length);
}

/* Bring the microphone, the amplifier and the sound stream up. */
void wifi_audio_init(void)
{
    MIC_Init();
    PM_SetAmp(PM_AMP_ON);
    PM_SetAmpGain(PM_AMPGAIN_80);
    OS_Sleep(500);
    NNS_SndStrmInit(&s_stream);
}

/* Set the audio up for periods of `msec` milliseconds of 16-bit 8 kHz sound: the microphone samples
 * into s_mic_buffer (two periods, looping) and the stream plays from s_stream_buffer, calling
 * `callback` with `mic_buffer` (the session passes s_mic_buffer) every period. */
void wifi_audio_stream_setup(NNSSndStrmCallback callback, void *mic_buffer, u32 msec)
{
    u8 channels[] = {VCHAT_STREAM_CHANNEL};
    BOOL enable;
    int channel_count;
    NNSSndStrmFormat format;
    u32 length;

    wifi_audio_init();
    enable = TRUE;
    channel_count = 1;
    format = NNS_SND_STRM_FORMAT_PCM16;
    length = msec * VCT_AUDIO_FRAME_RATE * 2 / 1000;
    s_mic_param.type = MIC_SAMPLING_TYPE_SIGNED_12BIT;
    s_mic_param.buffer = s_mic_buffer;
    s_mic_param.size = length * 2;
    s_mic_param.rate = VCHAT_MIC_SAMPLING_RATE;
    s_mic_param.loop_enable = enable;
    s_mic_param.full_callback = NULL;
    s_mic_param.full_arg = NULL;
    s_mic_start_pending = enable;
    NNS_SndStrmAllocChannel(&s_stream, channel_count, channels);
    NNS_SndStrmSetVolume(&s_stream, 0);
    NNS_SndStrmSetChannelVolume(&s_stream, VCHAT_STREAM_CHANNEL, 0);
    NNS_SndStrmSetup(&s_stream, format, s_stream_buffer, length * 2, VCHAT_STREAM_TIMER, 2,
                     callback, mic_buffer);
}

/* Free the stream's sound channel and turn the amplifier off. */
void wifi_audio_free(void)
{
    NNS_SndStrmFreeChannel(&s_stream);
    PM_SetAmp(PM_AMP_OFF);
}

/* Start the sound stream. */
void wifi_audio_stream_start(void)
{
    NNS_SndStrmStart(&s_stream);
}

/* Stop the microphone's sampling and the sound stream. */
void wifi_audio_stream_stop(void)
{
    MIC_StopAutoSampling();
    NNS_SndStrmStop(&s_stream);
}
