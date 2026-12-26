#include "sound.h"

#include "win.h"
#include <mmsystem.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

namespace {
constexpr int kBlock = 640, kBlocks = 4;  // 20 ms each, so effects start within about 80 ms
constexpr float kMusicGain = .38f, kEffectGain = .68f;

class Mixer {
public:
    void play(Sound s) {
        const auto samples = renderSound(s, s == Sound::Open ? step_++ * 3 : 0);
        std::lock_guard<std::mutex> l(m_);
        if (voices_.size() >= 8) voices_.erase(voices_.begin());
        voices_.push_back({samples, 0});
        wake();
    }
    void music(bool on) {
        std::lock_guard<std::mutex> l(m_);
        if (on == musicOn_) return;
        musicOn_ = on;
        if (on) wake();
    }
    void close() {
        {
            std::lock_guard<std::mutex> l(m_);
            stop_ = true;
        }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
    }

private:
    struct Voice { std::vector<float> v; size_t at; };

    void wake() {  // m_ is held
        if (stop_) return;
        if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
        cv_.notify_all();
    }
    bool wanted() const { return musicOn_ || level_ > 0 || !voices_.empty(); }  // m_ is held

    void run() {
        const std::vector<float> song = renderMusic();
        for (;;) {
            {
                std::unique_lock<std::mutex> l(m_);
                cv_.wait(l, [this] { return stop_ || wanted(); });
                if (stop_) return;
            }
            if (!stream(song)) {
                // No usable sound device. Drop the effects and try again a little later.
                std::unique_lock<std::mutex> l(m_);
                voices_.clear();
                level_ = 0;
                cv_.wait_for(l, std::chrono::seconds(3), [this] { return stop_; });
            }
        }
    }

    // Keeps the device open only while there is something to hear. Returns false on a device error.
    bool stream(const std::vector<float>& song) {
        WAVEFORMATEX f = {};
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = 1;
        f.nSamplesPerSec = kSampleRate;
        f.wBitsPerSample = 16;
        f.nBlockAlign = 2;
        f.nAvgBytesPerSec = kSampleRate * 2;
        HANDLE done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HWAVEOUT out = nullptr;
        if (waveOutOpen(&out, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(done), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            CloseHandle(done);
            return false;
        }
        int16_t data[kBlocks][kBlock];
        WAVEHDR h[kBlocks] = {};
        for (int i = 0; i < kBlocks; ++i) {
            h[i].lpData = reinterpret_cast<LPSTR>(data[i]);
            h[i].dwBufferLength = sizeof data[i];
            waveOutPrepareHeader(out, &h[i], sizeof h[i]);
            h[i].dwFlags |= WHDR_DONE;
        }
        bool ok = true;
        int quiet = 0;  // silent blocks in a row
        while (ok && quiet < 100) {
            bool wrote = false;
            for (int i = 0; ok && i < kBlocks; ++i) {
                if (!(h[i].dwFlags & WHDR_DONE)) continue;
                if (!mix(data[i], song, quiet)) goto end;
                h[i].dwFlags &= ~WHDR_DONE;
                ok = waveOutWrite(out, &h[i], sizeof h[i]) == MMSYSERR_NOERROR;
                wrote = true;
            }
            // A second without a finished block means the device has gone.
            if (!wrote && WaitForSingleObject(done, 1000) != WAIT_OBJECT_0) ok = false;
        }
    end:
        waveOutReset(out);
        for (auto& b : h) waveOutUnprepareHeader(out, &b, sizeof b);
        waveOutClose(out);
        CloseHandle(done);
        return ok;
    }

    bool mix(int16_t* out, const std::vector<float>& song, int& quiet) {
        std::lock_guard<std::mutex> l(m_);
        if (stop_) return false;
        quiet = wanted() ? 0 : quiet + 1;
        for (int i = 0; i < kBlock; ++i) {
            // Music fades in and out instead of clicking.
            level_ = std::clamp(level_ + (musicOn_ ? 1.f : -1.f) / (kSampleRate * .4f), 0.f, 1.f);
            float x = 0;
            if (level_ > 0) {
                x = song[at_] * level_ * kMusicGain;
                at_ = (at_ + 1) % song.size();
            }
            for (Voice& v : voices_)
                if (v.at < v.v.size()) x += v.v[v.at++] * kEffectGain;
            out[i] = static_cast<int16_t>(std::clamp(x, -1.f, 1.f) * 32000);
        }
        voices_.erase(std::remove_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.at >= v.v.size(); }),
                      voices_.end());
        return true;
    }

    std::mutex m_;
    std::condition_variable cv_;
    std::thread thread_;
    std::vector<Voice> voices_;
    bool musicOn_ = false, stop_ = false;
    float level_ = 0;
    size_t at_ = 0;
    int step_ = 0;
};

Mixer& mixer() {
    static Mixer m;
    return m;
}
}  // namespace

void playSound(Sound s) { mixer().play(s); }
void setMusic(bool on) { mixer().music(on); }
void closeSound() { mixer().close(); }
