#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <M5Unified.h>
#include <LittleFS.h>
#include <math.h>
#include "Config.h"

class AudioManager {
public:
    AudioManager() : _volume(100), _pcmBuf(nullptr), _pcmCap(0) {}

    void begin() {
        M5.Speaker.begin();
        M5.Speaker.setVolume(_volume);
    }

    // Goal: try WAV file first, fall back to synthesized whistle
    void playGoalShort() {
        if (playWavFile("/audio/goal.wav")) return;
        playGoalCelebration();
    }

    void playHalfTime()    { playHalfTimeWhistle(); }
    void playFullTime()    { playFullTimeWhistle(); }
    void playBootJingle()  { playBootFanfare(); }

    void playBootFrameSound(int frame) {
        int total = BOOT_ANIM_FRAMES;
        if (frame < 9 && frame % 3 == 0) {
            M5.Speaker.tone(660.0f, 60, -1, false);
        }
        if (frame == 10) M5.Speaker.tone(523.0f, 140, -1, false);
        if (frame == 12) M5.Speaker.tone(659.0f, 140, -1, false);
        if (frame == 14) M5.Speaker.tone(784.0f, 160, -1, false);
        if (frame == 16) M5.Speaker.tone(1047.0f, 200, -1, false);
        if (frame == 20) M5.Speaker.tone(784.0f, 200, -1, false);
        if (frame == 23) M5.Speaker.tone(988.0f, 220, -1, false);
        if (frame == 25) M5.Speaker.tone(1175.0f, 250, -1, false);
        if (frame == 29) {
            M5.Speaker.tone(523.0f, 80, -1, false); delay(30);
            M5.Speaker.tone(659.0f, 80, -1, false); delay(30);
            M5.Speaker.tone(784.0f, 80, -1, false); delay(30);
            M5.Speaker.tone(1047.0f, 350, -1, false);
        }
    }

    void setVolume(int vol) {
        _volume = constrain(vol, 0, 255);
        M5.Speaker.setVolume(_volume);
    }

    void playClick() { M5.Speaker.tone(880.0f, 30, -1, false); }

private:
    static constexpr uint32_t SAMPLE_RATE = 22050;

    struct WhistleSpec {
        float baseHz; float vibratoHz; float vibratoDepth;
        uint32_t durationMs; float attackRatio; float sustainRatio;
    };

    int _volume;
    int16_t* _pcmBuf;
    size_t   _pcmCap;

    static void* audioAlloc(size_t bytes) {
        void* ptr = nullptr;
        if (ESP.getPsramSize() > 0)
            ptr = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!ptr) ptr = heap_caps_malloc(bytes, MALLOC_CAP_8BIT);
        return ptr;
    }

    int16_t* ensurePcmBuffer(size_t samples) {
        size_t bytes = samples * sizeof(int16_t);
        if (_pcmBuf && _pcmCap >= bytes) return _pcmBuf;
        if (_pcmBuf) { free(_pcmBuf); _pcmBuf = nullptr; _pcmCap = 0; }
        _pcmBuf = (int16_t*)audioAlloc(bytes);
        if (_pcmBuf) _pcmCap = bytes;
        return _pcmBuf;
    }

    // Play a PCM WAV file from LittleFS. Returns true on success.
    bool playWavFile(const char* path) {
        if (!LittleFS.exists(path)) return false;

        File f = LittleFS.open(path, "rb");
        if (!f) return false;

        // Read RIFF header
        uint8_t riff[4]; f.read(riff, 4);
        if (riff[0]!='R' || riff[1]!='I' || riff[2]!='F' || riff[3]!='F') { f.close(); return false; }

        uint32_t fileSize; f.read((uint8_t*)&fileSize, 4);
        uint8_t wave[4]; f.read(wave, 4);
        if (wave[0]!='W' || wave[1]!='A' || wave[2]!='V' || wave[3]!='E') { f.close(); return false; }

        // Find fmt and data chunks
        uint32_t sampleRate = 22050;
        uint16_t numChannels = 1, bitsPerSample = 16;
        uint32_t dataSize = 0;
        uint32_t dataOffset = 0;

        while (f.available()) {
            uint8_t ckID[4]; f.read(ckID, 4);
            uint32_t ckSize; f.read((uint8_t*)&ckSize, 4);

            if (ckID[0]=='f' && ckID[1]=='m' && ckID[2]=='t' && ckID[3]==' ') {
                uint16_t audioFmt; f.read((uint8_t*)&audioFmt, 2);
                f.read((uint8_t*)&numChannels, 2);
                f.read((uint8_t*)&sampleRate, 4);
                f.read((uint8_t*)&sampleRate, 4); // byte rate - skip
                uint16_t blockAlign; f.read((uint8_t*)&blockAlign, 2);
                f.read((uint8_t*)&bitsPerSample, 2);
                // Skip remaining fmt chunk bytes
                if (ckSize > 16) f.seek(f.position() + ckSize - 16);
            }
            else if (ckID[0]=='d' && ckID[1]=='a' && ckID[2]=='t' && ckID[3]=='a') {
                dataSize = ckSize;
                dataOffset = f.position();
                break;
            }
            else {
                // Skip unknown chunk
                f.seek(f.position() + ckSize);
            }
        }

        if (dataSize == 0 || bitsPerSample != 16 || numChannels > 2) {
            f.close(); return false;
        }

        // Limit to reasonable size
        if (dataSize > 256000) dataSize = 256000;

        // Read PCM data
        int16_t* buf = ensurePcmBuffer(dataSize / 2);
        if (!buf) { f.close(); return false; }

        f.seek(dataOffset);
        size_t samples = dataSize / 2;
        f.read((uint8_t*)buf, dataSize);

        // If stereo, mix down to mono (simple average)
        if (numChannels == 2 && samples > 0) {
            int16_t* src = buf;
            int16_t* dst = buf;
            for (size_t i = 0; i < samples / 2; i++) {
                int32_t mixed = (int32_t)src[i*2] + (int32_t)src[i*2+1];
                dst[i] = (int16_t)(mixed / 2);
            }
            samples /= 2;
        }

        f.close();
        M5.Speaker.playRaw(buf, samples, sampleRate, false, 1, -1, true);
        return true;
    }

    // === Synthesized whistles (fallback) ===

    static float envelope(float t, float attack, float sustainEnd) {
        if (t < attack) return t / attack;
        if (t < sustainEnd) return 1.0f;
        float release = 1.0f - sustainEnd;
        if (release <= 0.001f) return 0.0f;
        float r = 1.0f - (t - sustainEnd) / release;
        return r * r;
    }

    void synthesizeWhistle(const WhistleSpec& spec) {
        size_t n = (SAMPLE_RATE * spec.durationMs) / 1000;
        if (n < 64) n = 64;
        int16_t* buf = ensurePcmBuffer(n);
        if (!buf) return;

        float attackEnd = spec.attackRatio;
        float sustainEnd = spec.attackRatio + spec.sustainRatio;
        if (sustainEnd > 0.95f) sustainEnd = 0.95f;

        for (size_t i = 0; i < n; i++) {
            float t = (float)i / (float)SAMPLE_RATE;
            float norm = (float)i / (float)n;
            float env = envelope(norm, attackEnd, sustainEnd);
            float vibrato = spec.vibratoDepth * sinf(2.0f * (float)M_PI * spec.vibratoHz * t);
            float freq = spec.baseHz + vibrato;
            float phase = 2.0f * (float)M_PI * freq * t;
            float s = 0.50f * sinf(phase) + 0.25f * sinf(phase*2.0f)
                    + 0.15f * sinf(phase*3.0f) + 0.07f * sinf(phase*4.0f)
                    + 0.03f * sinf(phase*5.0f);
            float noise = ((float)((i * 1103515245 + 12345) & 0xFF) / 127.5f) - 1.0f;
            s += noise * 0.03f * env;
            float amp = env * 10000.0f;
            int32_t v = (int32_t)(s * amp);
            if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
            buf[i] = (int16_t)v;
        }
        M5.Speaker.playRaw(buf, n, SAMPLE_RATE, false, 1, -1, true);
    }

    void playWhistle(const WhistleSpec& spec) { synthesizeWhistle(spec); delay(spec.durationMs + 30); }
    void playGap(uint32_t ms) { delay(ms); }

    void playGoalCelebration() {
        playWhistle({2800.0f, 10.0f, 80.0f,  120, 0.06f, 0.50f});
        playGap(50);
        playWhistle({3100.0f, 12.0f, 100.0f, 140, 0.06f, 0.50f});
        playGap(40);
        playWhistle({3400.0f, 14.0f, 120.0f, 480, 0.05f, 0.70f});
        playGap(80);
        M5.Speaker.tone(784.0f, 120, -1, false); delay(130);
        M5.Speaker.tone(988.0f, 120, -1, false); delay(130);
        M5.Speaker.tone(1175.0f, 300, -1, false); delay(320);
    }

    void playHalfTimeWhistle() {
        playWhistle({2900.0f, 8.0f, 80.0f, 2400, 0.04f, 0.85f});
    }

    void playFullTimeWhistle() {
        playWhistle({2850.0f, 7.0f, 70.0f, 800, 0.05f, 0.80f});
        playGap(250);
        playWhistle({2750.0f, 6.0f, 60.0f, 1000, 0.05f, 0.78f});
        playGap(200);
        playWhistle({2650.0f, 5.0f, 50.0f, 400, 0.04f, 0.60f});
    }

    void playBootFanfare() {
        const struct { float hz; uint32_t ms; } notes[] = {
            {392.0f, 120}, {440.0f, 120}, {494.0f, 120},
            {523.0f, 140}, {587.0f, 140}, {659.0f, 140},
            {698.0f, 160}, {784.0f, 180}, {880.0f, 200},
            {988.0f, 220}, {1047.0f, 400}
        };
        for (size_t i = 0; i < sizeof(notes)/sizeof(notes[0]); i++) {
            M5.Speaker.tone(notes[i].hz, notes[i].ms, -1, i == 0);
            delay(notes[i].ms - 20);
        }
    }
};

#endif
