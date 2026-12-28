/* wifi_voice_chat.hpp: the Wi-Fi voice chat's session and its microphone / sound-stream audio
 * (the stream and microphone callbacks and the stream setup are the file's own, declared there). */
#ifndef IOH_WIFI_VOICE_CHAT_HPP
#define IOH_WIFI_VOICE_CHAT_HPP

#include <vct.h>

void wifi_vchat_event_callback(u8 aid, VCTEvent event, VCTSession *session, void *userData);
int wifi_vchat_session_start(void);
void wifi_vchat_peer_sync(void);
void wifi_vchat_session_stop(void);
void wifi_audio_init(void);
void wifi_audio_free(void);
void wifi_audio_stream_start(void);
void wifi_audio_stream_stop(void);

/* The voice chat's send countdown: wifi_vchat_session_start sets it and
 * wifi_vchat_stream_callback counts it down once per period, sending once it reaches 0.
 * FarmMain.cpp defines it. */
extern int wifi_vchat_send_countdown;

#endif
