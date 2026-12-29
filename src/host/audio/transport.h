// Included by desktop.c after the output gate and EQ. Only the UI owns
// decoders. The callback can change roles, but cannot open or free a slot.
#pragma once
extern int eg_open_sink(int index);
extern void eg_audio_lock(void), eg_audio_unlock(void);
extern unsigned eg_audio_rate(void), eg_pcm_read(Music,float *,unsigned);
static struct { PCM pcm; Music music; } decks[3];
static float pitch_ratio=1;

// A pushed source uses one of the same three rings, without a raylib decoder.
// Only the producer thread owns these two fields. The mixer sees the ordinary
// written/end cursors and waits for more frames until the producer declares EOF.
enum { STREAM_RATE=48000 };
static PCM *stream_pcm;
static unsigned stream_frames;

static void collect_decks(void) {
    for (int i=0;i<3;i++) {
        PCM *p=&decks[i].pcm;
        if (!decks[i].music.ctxData && p!=stream_pcm) continue;
        eg_audio_lock();
        int unused=p!=mix.current && p!=mix.tail && p!=mix.next;
        eg_audio_unlock();
        if (!unused) continue;
        if (p==stream_pcm) stream_pcm=NULL;
        else {
            UnloadMusicStream(decks[i].music);
            decks[i].music=(Music){0};
        }
    }
}

static int free_deck(void) {
    collect_decks();
    for (int i=0;i<3;i++) {
        if (!decks[i].music.ctxData && &decks[i].pcm!=stream_pcm) return i;
    }
    return -1;
}

static void refill(PCM *p,Music music) {
    eg_audio_lock();
    unsigned begin=p->written;
    unsigned space=PCM_CAPACITY-(begin-history(p));
    unsigned ahead=begin-(unsigned)p->position;
    unsigned count=p->end-begin;
    eg_audio_unlock();
    if (!count || !space || ahead>=p->rate/2) return;
    if (count>space) count=space;
    if (count>p->rate*3/4-ahead) count=p->rate*3/4-ahead;
    unsigned done=0, channels=music.stream.channels;
    float block[2048*8];
    while (done<count) {
        unsigned n=count-done;
        if (n>2048) n=2048;
        unsigned got=eg_pcm_read(music,block,n);
        if (!got) break;
        for (unsigned j=0;j<got;j++) {
            float *frame=block+j*channels;
            p->samples[(begin+done+j)&PCM_MASK]=(Stereo){frame[0],frame[channels>1]};
        }
        done+=got;
    }
    eg_audio_lock();
    p->written=begin+done;
    if (done<count) p->end=p->written;
    eg_audio_unlock();
}

static PCM *open_deck(const char *path,size_t n) {
    int i=free_deck();
    if (i<0) return NULL;
    Music m=LoadMusicStream(cstring(path,n));
    if (!IsMusicValid(m) || !m.stream.channels || m.stream.channels>8 ||
        m.stream.sampleRate<1000 || m.stream.sampleRate>384000) {
        if (m.ctxData) UnloadMusicStream(m);
        return NULL;
    }
    m.looping=false;
    decks[i].music=m;
    PCM *p=&decks[i].pcm;
    memset(p,0,sizeof *p);
    p->rate=m.stream.sampleRate;
    p->end=m.frameCount;
    refill(p,m);
    if (p->written) return p;
    collect_decks();
    return NULL;
}

static int playing(void) {
    eg_audio_lock();
    int running=mix.current && mix.armed && !mix.paused;
    eg_audio_unlock();
    return running;
}

void eg_close_audio(void);
int eg_switch_output(int index) {
    if (IsAudioDeviceReady()) eg_close_audio();
    if (index==-1) InitAudioDevice();
    else if (!eg_open_sink(index)) return 0;
    if (!IsAudioDeviceReady()) return 0;
    SetAudioStreamBufferSizeDefault(8192);
    mix=(Mixer){.rate=eg_audio_rate(),.speed=1,.pitch=pitch_ratio};
    atomic_store(&close_gate,1);
    atomic_fetch_add(&flush,1);
    AttachAudioMixedProcessor(process);
    return 1;
}

int eg_unprepare(void) {
    if (!IsAudioDeviceReady()) return 0;
    eg_audio_lock();
    mix.next=NULL;
    int changed=mix.changed;
    mix.changed=0;
    eg_audio_unlock();
    collect_decks();
    return changed;
}

int eg_prepare(const char *p,size_t n,float seconds) {
    if (!IsAudioDeviceReady()) return 0;
    eg_unprepare();
    eg_audio_lock();
    int allowed=mix.current && !mix.changed &&
        (mix.current!=stream_pcm || stream_pcm->end==stream_pcm->written);
    eg_audio_unlock();
    if (!allowed) return 0;
    PCM *next=open_deck(p,n);
    if (!next) return 0;
    eg_audio_lock();
    mix.next=next;
    mix.overlap=(uint64_t)llround(fmax(0,fmin(seconds,864000))*mix.rate);
    eg_audio_unlock();
    return 1;
}

static void start_deck(PCM *next,int overlap) {
    // Replacing a live producer must never leave a starving tail in the mix.
    int keep=overlap && !stream_pcm && playing();
    if (!keep && playing()) fade_out();
    eg_audio_lock();
    mix.tail=keep ? mix.current : NULL;
    mix.current=next;
    mix.duration=0;
    mix.armed=keep;
    mix.reserve_gain=1;
    mix.fade=0;
    mix.changed=mix.paused=0;
    if (!keep) atomic_fetch_add(&flush,1);
    eg_audio_unlock();
    collect_decks();
}

int eg_load(const char *p,size_t n,int overlap) {
    if (!IsAudioDeviceReady() && !eg_switch_output(-1)) return 0;
    eg_unprepare();
    PCM *next=open_deck(p,n);
    if (!next) return 0;
    start_deck(next,overlap);
    return 1;
}

int eg_stream_load(uint64_t seconds) {
    if (!seconds || seconds>86400) return 0;
    if (!IsAudioDeviceReady() && !eg_switch_output(-1)) return 0;
    eg_unprepare();
    int i=free_deck();
    if (i<0) return 0;
    PCM *p=&decks[i].pcm;
    memset(p,0,sizeof *p);
    p->rate=STREAM_RATE;
    // Duration is a display estimate, never a playback cutoff. The 32-bit
    // frame domain covers the full day plus over 50 minutes of headroom.
    p->end=UINT32_MAX;
    start_deck(p,0);
    stream_pcm=p;
    stream_frames=(unsigned)(seconds*STREAM_RATE);
    return 1;
}

static float stream_sample(const uint8_t *bytes) {
    int value=bytes[0]+256*bytes[1];
    return (value>=32768 ? value-65536 : value)/32768.f;
}

// The main thread retains unconsumed bytes. As for local decoder refills,
// never hold the device lock while converting or copying into the free span.
uint64_t eg_stream_write(const uint8_t *data,size_t bytes) {
    PCM *p=stream_pcm;
    if (!p || bytes<4 || !IsAudioDeviceReady()) return 0;
    eg_audio_lock();
    unsigned begin=p->written;
    unsigned space=PCM_CAPACITY-(begin-history(p));
    if (space>p->end-begin) space=p->end-begin;
    eg_audio_unlock();
    unsigned count=bytes/4<space ? (unsigned)(bytes/4) : space;
    if (!count) return 0;
    for (unsigned j=0;j<count;j++,data+=4) {
        p->samples[(begin+j)&PCM_MASK]=(Stereo){stream_sample(data),stream_sample(data+2)};
    }
    eg_audio_lock();
    p->written=begin+count;
    if (p->written>stream_frames) stream_frames=p->written;
    eg_audio_unlock();
    return 4*count;
}

void eg_stream_end(void) {
    if (!stream_pcm || !IsAudioDeviceReady()) return;
    eg_audio_lock();
    stream_frames=stream_pcm->end=stream_pcm->written;
    eg_audio_unlock();
}

int eg_stream_pending(void) {
    if (!stream_pcm || !IsAudioDeviceReady()) return 0;
    eg_audio_lock();
    int pending=mix.current==stream_pcm && !mix.paused && !ready(stream_pcm);
    eg_audio_unlock();
    return pending;
}

void eg_stop(void) {
    if (!IsAudioDeviceReady()) return;
    if (playing()) fade_out();
    eg_audio_lock();
    mix.current=mix.next=mix.tail=NULL;
    mix.changed=mix.armed=0;
    atomic_store(&close_gate,1);
    atomic_fetch_add(&flush,1);
    eg_audio_unlock();
    collect_decks();
}

void eg_pause(int paused) {
    if (!IsAudioDeviceReady()) return;
    if (paused && playing()) fade_out();
    eg_audio_lock();
    mix.paused=paused;
    if (!paused) mix.armed=0; // wait for the next pump's gain
    eg_audio_unlock();
}

static void reset_cursor(PCM *p,unsigned frame,unsigned end) {
    p->position=p->written=p->start=frame;
    p->end=end;
    p->step=p->hop=p->buffering=0;
}

// Reposition only the consumer. The UI owns both writes and seeks, so the
// retained span cannot be overwritten while the callback fades out. With no
// prepared deck the callback cannot switch sources during that interval.
bool eg_stream_seek(float seconds) {
    PCM *p=stream_pcm;
    if (!p || !IsAudioDeviceReady() || !(seconds>=0 && seconds<=86400)) return false;
    unsigned frame=(unsigned)((double)seconds*STREAM_RATE);
    eg_audio_lock();
    unsigned retained=history(p);
    int hit=mix.current==p && !mix.next && !mix.tail && !mix.changed &&
        retained<=frame && frame<p->written;
    int fade=mix.armed && !mix.paused;
    eg_audio_unlock();
    if (!hit) return false;
    if (fade) fade_out();
    eg_audio_lock();
    mix.armed=0;
    mix.reserve_gain=1;
    atomic_fetch_add(&flush,1);
    // A rewind must not reclaim history already reused by the producer.
    // Clamp the next refill and grain search to the same retained span.
    p->start=retained;
    p->position=frame;
    p->step=p->hop=p->buffering=0;
    eg_audio_unlock();
    return true;
}

void eg_seek(float seconds) {
    if (!IsAudioDeviceReady()) return;
    eg_unprepare();
    if (playing()) fade_out();
    eg_audio_lock();
    PCM *p=mix.current;
    mix.armed=mix.changed=0;
    mix.reserve_gain=1;
    mix.tail=NULL;
    atomic_fetch_add(&flush,1);
    if (p && p==stream_pcm) {
        unsigned frame=(unsigned)fmin(stream_frames,fmax(0,(double)seconds*p->rate));
        reset_cursor(p,frame,UINT32_MAX);
    }
    eg_audio_unlock();
    collect_decks();
    if (!p || p==stream_pcm) return;
    for (int i=0;i<3;i++) if (&decks[i].pcm==p) {
        Music music=decks[i].music;
        unsigned frame=(unsigned)fmin(music.frameCount,fmax(0,(double)seconds*p->rate));
        SeekMusicStream(music,(float)frame/p->rate);
        reset_cursor(p,frame,music.frameCount);
        refill(p,music);
    }
}

void eg_pitch(int semitones) {
    pitch_ratio=exp2f(fmaxf(-12,fminf(12,semitones))/12);
    if (!IsAudioDeviceReady()) return;
    eg_audio_lock();
    mix.pitch=pitch_ratio;
    eg_audio_unlock();
}

int eg_pump(float vol,float speed,int fx,float fade) {
    if (!IsAudioDeviceReady()) return 0;
    atomic_store(&preset,fx);
    collect_decks();
    for (int i=0;i<3;i++) if (decks[i].music.ctxData)
        refill(&decks[i].pcm,decks[i].music);
    eg_audio_lock();
    mix.volume=vol;
    mix.speed=fmaxf(.5f,fminf(2,speed));
    mix.fade=fmaxf(0,fminf(1,fade));
    if (!mix.duration && mix.fade>=1) mix.tail=NULL;
    mix.armed=1;
    int alive=mix.current && !mix.paused && (mix.current->position<mix.current->end || mix.next);
    int status=mix.changed ? 2 : alive;
    mix.changed=0;
    atomic_store(&close_gate,mix.paused);
    eg_audio_unlock();
    return status;
}

float eg_time(int which) {
    if (which==2) return atomic_load(&meter)*0.001f;
    if (!IsAudioDeviceReady()) return 0;
    eg_audio_lock();
    PCM *p=mix.current;
    float value=0;
    if (p) {
        unsigned length=p==stream_pcm ? stream_frames : p->end;
        value=(float)((which ? length : p->position)/p->rate);
    }
    eg_audio_unlock();
    return value;
}

void eg_close_audio(void) {
    if (IsAudioDeviceReady()) {
        eg_stop();
        DetachAudioMixedProcessor(process);
        CloseAudioDevice();
        atomic_store(&probe,0);
        atomic_store(&close_gate,0);
        atomic_store(&meter,0);
    }
}
