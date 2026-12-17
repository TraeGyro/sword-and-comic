


#include "game.h"
#include <math.h>

#define SAMPLE_RATE 44100
#define BGM_VOL     0.10f    
#define SFX_VOL     0.30f    

typedef struct {
    int   active;
    int   id;          
    float t;           
    float dur;         
    float pitch;       
    float phase;       
} SfxSlot;

static SfxSlot g_sfx[MAX_SFX];
static SDL_AudioDeviceID g_dev;
static int   g_bgmNote;      
static float g_bgmT;         
static Uint32 g_noise = 0x12345678;


#define BGM_N 16
static const struct { float f, d; } BGM_NOTES[BGM_N] = {
    {329.63f, 0.25f}, {392.00f, 0.25f}, {440.00f, 0.25f}, {523.25f, 0.50f},
    {440.00f, 0.25f}, {392.00f, 0.25f}, {329.63f, 0.25f}, {293.66f, 0.50f},
    {329.63f, 0.25f}, {440.00f, 0.25f}, {523.25f, 0.25f}, {659.25f, 0.50f},
    {587.33f, 0.25f}, {523.25f, 0.25f}, {440.00f, 0.50f}, {392.00f, 0.50f},
};

static float sfx_dur(int id)
{
    switch (id) {
    case SFX_HIT:   return 0.12f;
    case SFX_SHOOT: return 0.18f;
    case SFX_JUMP:  return 0.18f;
    case SFX_PICK:  return 0.15f;
    case SFX_HURT:  return 0.20f;
    case SFX_ALERT: return 0.14f;   
    case SFX_COUNT: return 0.10f;   
    case SFX_GO:    return 0.30f;   
    case SFX_WIN:   return 0.70f;
    default:        return 0.10f;
    }
}

static float noise(void)
{
    g_noise = g_noise * 1103515245u + 12345u;
    return ((g_noise >> 16) & 0xFFFF) / 32768.0f - 1.0f;
}


static float sfx_sample(SfxSlot *sl)
{
    float t = sl->t;
    float env = 1.0f - t / sl->dur;
    if (env < 0) env = 0;
    float f = 220.0f;
    float v;

    switch (sl->id) {
    case SFX_HIT:   
        f = 180.0f * sl->pitch;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) > 0 ? 1.0f : -1.0f) * 0.6f + noise() * 0.5f;
        break;
    case SFX_HURT:  
        f = 140.0f * sl->pitch;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) > 0 ? 1.0f : -1.0f) * 0.7f + noise() * 0.3f;
        break;
    case SFX_SHOOT: 
        f = 900.0f * sl->pitch - t * 3800.0f;
        if (f < 120) f = 120;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) > 0 ? 1.0f : -1.0f) * 0.55f + noise() * 0.3f;
        break;
    case SFX_JUMP:  
        f = 250.0f + t * 2200.0f;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) > 0 ? 1.0f : -1.0f) * 0.5f;
        break;
    case SFX_PICK:  
        f = 880.0f * sl->pitch;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = sinf(sl->phase) * 0.5f + sinf(sl->phase * 1.5f) * 0.3f;
        break;
    case SFX_ALERT: 
        f = 1318.5f * sl->pitch;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) * 0.45f + sinf(sl->phase * 2.0f) * 0.25f
             + sinf(sl->phase * 3.0f) * 0.12f) * 0.7f;
        break;
    case SFX_COUNT: 
        f = 660.0f * sl->pitch;   
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = sinf(sl->phase) * 0.5f + sinf(sl->phase * 2.0f) * 0.15f;
        break;
    case SFX_GO:    
        f = 600.0f * sl->pitch + t * 2700.0f;
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        v = (sinf(sl->phase) * 0.5f + sinf(sl->phase * 2.0f) * 0.18f) * 0.85f;
        break;
    case SFX_WIN: { 
        static const float arp[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
        int idx = (int)(t / 0.15f);
        if (idx > 3) idx = 3;
        float tt = t - idx * 0.15f;
        f = arp[idx];
        sl->phase += 6.2831853f * f / SAMPLE_RATE;
        float a = 1.0f - tt / 0.16f;
        if (a < 0) a = 0;
        v = (sinf(sl->phase) + sinf(sl->phase * 2) * 0.4f) * 0.5f * a;
        break;
    }
    default:
        v = 0;
        break;
    }
    return v * env;
}


static void SDLCALL audio_cb(void *udata, Uint8 *stream, int len)
{
    (void)udata;
    Sint16 *out = (Sint16 *)stream;
    int n = len / (int)sizeof(Sint16);
    float dt = 1.0f / SAMPLE_RATE;

    for (int i = 0; i < n; i++) {
        
        g_bgmT += dt;
        if (g_bgmT >= BGM_NOTES[g_bgmNote].d) {
            g_bgmT -= BGM_NOTES[g_bgmNote].d;
            g_bgmNote = (g_bgmNote + 1) % BGM_N;
        }
        float bf = BGM_NOTES[g_bgmNote].f;
        float bt = g_bgmT;
        float bd = BGM_NOTES[g_bgmNote].d;
        
        float envIn = bt < 0.02f ? bt / 0.02f : 1.0f;
        float envOut = (bd - bt) < 0.02f ? (bd - bt) / 0.02f : 1.0f;
        float bgm = (sinf(6.2831853f * bf * bt) * 0.6f
                     + sinf(6.2831853f * bf * 2 * bt) * 0.25f
                     + sinf(6.2831853f * bf * 3 * bt) * 0.15f)
                    * envIn * envOut;

        float mix = bgm * BGM_VOL;

        
        for (int s = 0; s < MAX_SFX; s++) {
            SfxSlot *sl = &g_sfx[s];
            if (!sl->active) continue;
            sl->t += dt;
            if (sl->t >= sl->dur) {
                sl->active = 0;
                continue;
            }
            mix += sfx_sample(sl) * SFX_VOL;
        }

        if (mix > 1.0f) mix = 1.0f;
        if (mix < -1.0f) mix = -1.0f;
        out[i] = (Sint16)(mix * 32767.0f);
    }
}

int audio_init(void)
{
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16LSB;
    want.channels = 1;
    want.samples = 1024;
    want.callback = audio_cb;

    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_dev == 0) {
        SDL_Log("音频初始化失败: %s", SDL_GetError());
        return -1;
    }
    SDL_PauseAudioDevice(g_dev, 0);   
    return 0;
}

void audio_play(int sfxId, float pitch)
{
    for (int s = 0; s < MAX_SFX; s++) {
        if (!g_sfx[s].active) {
            g_sfx[s].active = 1;
            g_sfx[s].id = sfxId;
            g_sfx[s].t = 0;
            g_sfx[s].dur = sfx_dur(sfxId);
            g_sfx[s].pitch = pitch;
            g_sfx[s].phase = 0;
            return;
        }
    }
}

void audio_free(void)
{
    if (g_dev != 0) {
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
}
