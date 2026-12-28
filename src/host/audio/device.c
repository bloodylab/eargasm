// Compile in the pinned audio module's translation unit. This keeps its mixer,
// synchronization and shutdown path intact while allowing a nondefault sink.
#include <raudio.c>
#include <stdint.h>
#include <string.h>

enum { MAX_SINKS = 128 };
static struct {
    ma_backend backend;
    ma_device_id ids[MAX_SINKS];
    char names[MAX_SINKS][MA_MAX_DEVICE_NAME_LENGTH + 1];
    ma_uint32 count;
} sinks;

// Only the UI thread enumerates. Copy the results before releasing the
// context, which owns both the list and the platform strings.
uint64_t eg_outputs(void) {
    ma_context temporary;
    ma_context *context=&AUDIO.System.context;
    sinks.count=0;
    if (!AUDIO.System.isReady) {
        if (ma_context_init(NULL,0,NULL,&temporary)!=MA_SUCCESS) return 0;
        context=&temporary;
    }
    ma_device_info *list=NULL;
    ma_uint32 count=0;
    if (ma_context_get_devices(context,&list,&count,NULL,NULL)==MA_SUCCESS) {
        sinks.backend=context->backend;
        for (ma_uint32 i=0;i<count && sinks.count<MAX_SINKS;i++) {
            if (!list[i].name[0]) continue;
            ma_uint32 j=sinks.count++;
            sinks.ids[j]=list[i].id;
            memcpy(sinks.names[j],list[i].name,sizeof sinks.names[j]);
            sinks.names[j][MA_MAX_DEVICE_NAME_LENGTH]=0;
        }
    }
    if (context==&temporary) ma_context_uninit(context);
    return sinks.count;
}

uint64_t eg_output_info(uint64_t index,int identifier,uint8_t *dest,size_t cap) {
    if (index>=sinks.count) return 0;
    if (identifier) {
        // Use the same complete ID as ma_device_id_equal and namespace
        // it by backend. Only its digest is stored in the user's profile.
        if (cap<1+sizeof(ma_device_id)) return 0;
        dest[0]=(uint8_t)sinks.backend;
        memcpy(dest+1,&sinks.ids[index],sizeof(ma_device_id));
        return 1+sizeof(ma_device_id);
    }
    size_t n=strlen(sinks.names[index]);
    if (n>cap) return 0;
    memcpy(dest,sinks.names[index],n);
    return n;
}

int eg_output_status(void) {
    if (!AUDIO.System.isReady) return 0;
    return ma_device_is_started(&AUDIO.System.device) ? 1 : -1;
}

// Mirror the pinned InitAudioDevice configuration. The backend must match
// the enumeration and the device ID must belong to that same snapshot.
int eg_open_sink(int index) {
    if (AUDIO.System.isReady || index<0 || (ma_uint32)index>=sinks.count) return 0;
    if (ma_context_init(&sinks.backend,1,NULL,&AUDIO.System.context)!=MA_SUCCESS) return 0;
    ma_device_config config=ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID=&sinks.ids[index];
    config.playback.format=AUDIO_DEVICE_FORMAT;
    config.playback.channels=AUDIO_DEVICE_CHANNELS;
    config.sampleRate=AUDIO_DEVICE_SAMPLE_RATE;
    config.periodSizeInFrames=AUDIO_DEVICE_PERIOD_SIZE_IN_FRAMES;
    config.dataCallback=OnSendAudioDataToDevice;
    config.noPreSilencedOutputBuffer=MA_TRUE;
    config.noFixedSizedCallback=MA_TRUE;
    if (ma_device_init(&AUDIO.System.context,&config,&AUDIO.System.device)!=MA_SUCCESS) goto context;
    if (ma_mutex_init(&AUDIO.System.lock)!=MA_SUCCESS) goto device;
    if (ma_device_start(&AUDIO.System.device)!=MA_SUCCESS) goto lock;
    AUDIO.System.isReady=true;
    return 1;
lock:
    ma_mutex_uninit(&AUDIO.System.lock);
device:
    ma_device_uninit(&AUDIO.System.device);
context:
    ma_context_uninit(&AUDIO.System.context);
    return 0;
}

// The mixed processor runs under raylib's existing device lock. Publish
// ring cursors under the same lock, but never perform file I/O while held.
void eg_audio_lock(void) { ma_mutex_lock(&AUDIO.System.lock); }
void eg_audio_unlock(void) { ma_mutex_unlock(&AUDIO.System.lock); }
unsigned eg_audio_rate(void) { return AUDIO.System.device.sampleRate; }

// Decoders live on the producer thread. Never rewind or zero-pad a short
// final block, as the following sample can belong to a different file.
unsigned eg_pcm_read(Music m, float *out, unsigned count) {
    switch (m.ctxType) {
#if SUPPORT_FILEFORMAT_WAV
        case MUSIC_AUDIO_WAV: return (unsigned)drwav_read_pcm_frames_f32(m.ctxData,count,out);
#endif
#if SUPPORT_FILEFORMAT_FLAC
        case MUSIC_AUDIO_FLAC: return (unsigned)drflac_read_pcm_frames_f32(m.ctxData,count,out);
#endif
#if SUPPORT_FILEFORMAT_MP3
        case MUSIC_AUDIO_MP3: return (unsigned)drmp3_read_pcm_frames_f32(m.ctxData,count,out);
#endif
#if SUPPORT_FILEFORMAT_OGG
        case MUSIC_AUDIO_OGG: return (unsigned)stb_vorbis_get_samples_float_interleaved(
            m.ctxData,m.stream.channels,out,(int)(count*m.stream.channels));
#endif
#if SUPPORT_FILEFORMAT_QOA
        case MUSIC_AUDIO_QOA: return qoaplay_decode(m.ctxData,out,(int)count);
#endif
#if SUPPORT_FILEFORMAT_XM
        case MUSIC_MODULE_XM: jar_xm_generate_samples(m.ctxData,out,count); return count;
#endif
#if SUPPORT_FILEFORMAT_MOD
        case MUSIC_MODULE_MOD: {
            short samples[4096];
            if (count>2048) return 0;
            jar_mod_fillbuffer(m.ctxData,samples,count,0);
            for (unsigned i=0;i<2*count;i++) out[i]=samples[i]/32768.f;
            return count;
        }
#endif
        default: return 0;
    }
}
