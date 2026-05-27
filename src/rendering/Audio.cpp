#include "rendering/Audio.hpp"
#include "raylib.h"
#include <cmath>
#include <vector>
#include <numbers>

namespace orion {

namespace {

constexpr int    SAMPLE_RATE = 22050;
constexpr float  TAU = 2.0f * std::numbers::pi_v<float>;

// Generate a short sound. envelope = attack/decay shape, freq glides freq1 -> freq2.
Sound generate_tone(float duration_s, float freq1, float freq2,
                    float vol = 0.4f, float square_mix = 0.0f) {
    int n = static_cast<int>(duration_s * SAMPLE_RATE);
    std::vector<short> samples(static_cast<std::size_t>(n));
    float phase = 0.0f;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(n);
        float freq = freq1 + (freq2 - freq1) * t;
        phase += TAU * freq / static_cast<float>(SAMPLE_RATE);
        // ADSR-ish envelope: quick attack, exponential decay.
        float env = std::exp(-3.0f * t) * (1.0f - std::exp(-30.0f * t));
        float sine = std::sin(phase);
        float square = sine >= 0.0f ? 1.0f : -1.0f;
        float mixed = sine * (1.0f - square_mix) + square * square_mix;
        float s = mixed * env * vol;
        samples[static_cast<std::size_t>(i)] = static_cast<short>(s * 32760.0f);
    }
    Wave w{};
    w.frameCount = static_cast<unsigned int>(n);
    w.sampleRate = SAMPLE_RATE;
    w.sampleSize = 16;
    w.channels   = 1;
    w.data       = samples.data();
    Sound out = LoadSoundFromWave(w);
    // Sound copies the data, so 'samples' going out of scope is fine.
    return out;
}

Sound generate_noise_burst(float duration_s, float vol = 0.5f) {
    int n = static_cast<int>(duration_s * SAMPLE_RATE);
    std::vector<short> samples(static_cast<std::size_t>(n));
    unsigned int rng = 0x12345678u;
    for (int i = 0; i < n; ++i) {
        rng = rng * 1664525u + 1013904223u;
        float white = (static_cast<float>(static_cast<int>(rng >> 16) & 0xFFFF) / 32768.0f) - 1.0f;
        float t = static_cast<float>(i) / static_cast<float>(n);
        float env = std::exp(-5.0f * t);
        samples[static_cast<std::size_t>(i)] = static_cast<short>(white * env * vol * 32760.0f);
    }
    Wave w{};
    w.frameCount = static_cast<unsigned int>(n);
    w.sampleRate = SAMPLE_RATE;
    w.sampleSize = 16;
    w.channels   = 1;
    w.data       = samples.data();
    return LoadSoundFromWave(w);
}

} // namespace

void Audio::init() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;

    auto* click    = new Sound(generate_tone(0.06f, 1400.0f, 1100.0f, 0.25f, 0.0f));
    auto* endturn  = new Sound(generate_tone(0.4f, 220.0f,  330.0f, 0.35f, 0.0f));
    auto* victory  = new Sound(generate_tone(1.2f, 440.0f,  880.0f, 0.50f, 0.2f));
    auto* combat   = new Sound(generate_noise_burst(0.3f, 0.45f));
    click_sound_    = click;
    end_turn_sound_ = endturn;
    victory_sound_  = victory;
    combat_sound_   = combat;

    // Ambient drone stream: write sine waves at low frequency procedurally.
    AudioStream* stream = new AudioStream(LoadAudioStream(SAMPLE_RATE, 16, 1));
    SetAudioStreamVolume(*stream, 0.10f);
    PlayAudioStream(*stream);
    drone_stream_ = stream;

    initialized_ = true;
}

void Audio::shutdown() {
    if (!initialized_) return;
    auto del_sound = [](void* p){
        if (!p) return;
        auto* s = static_cast<Sound*>(p);
        UnloadSound(*s);
        delete s;
    };
    del_sound(click_sound_);
    del_sound(end_turn_sound_);
    del_sound(victory_sound_);
    del_sound(combat_sound_);
    if (drone_stream_) {
        auto* st = static_cast<AudioStream*>(drone_stream_);
        StopAudioStream(*st);
        UnloadAudioStream(*st);
        delete st;
    }
    CloseAudioDevice();
    initialized_ = false;
}

void Audio::play_click()    { if (click_sound_)    PlaySound(*static_cast<Sound*>(click_sound_)); }
void Audio::play_end_turn() { if (end_turn_sound_) PlaySound(*static_cast<Sound*>(end_turn_sound_)); }
void Audio::play_victory()  { if (victory_sound_)  PlaySound(*static_cast<Sound*>(victory_sound_)); }
void Audio::play_combat()   { if (combat_sound_)   PlaySound(*static_cast<Sound*>(combat_sound_)); }

void Audio::update_ambient() {
    if (!initialized_ || !drone_stream_) return;
    auto* stream = static_cast<AudioStream*>(drone_stream_);
    if (!IsAudioStreamProcessed(*stream)) return;

    // Fill a small buffer with overlapping sine waves to make a soft drone.
    const int frames = 1024;
    static short buffer[frames];
    for (int i = 0; i < frames; ++i) {
        drone_phase_ += TAU * 55.0f / static_cast<float>(SAMPLE_RATE);
        float a = std::sin(drone_phase_);
        float b = std::sin(drone_phase_ * 1.5f) * 0.5f;
        float c = std::sin(drone_phase_ * 0.5f) * 0.3f;
        float s = (a + b + c) * 0.18f;
        buffer[i] = static_cast<short>(s * 32760.0f);
    }
    UpdateAudioStream(*stream, buffer, frames);
}

void Audio::set_master_volume(float v) {
    SetMasterVolume(v);
}

} // namespace orion
