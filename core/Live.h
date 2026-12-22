// Real-time host for one circuit: lock-free engine replacement while audio runs, plus oversampling.
#pragma once
#include "Engine.h"
#include <atomic>

namespace gcl {

// Runs an Engine on the audio thread while another thread builds replacements.
// The audio thread never allocates, frees, locks, or solves for an operating point.
class LiveCircuit {
public:
    LiveCircuit() = default;
    ~LiveCircuit();
    // Builder thread. knobOnly: same circuit with a control moved, so the new engine continues
    // from the charge on every capacitor; otherwise it fades in from its own settled bias point.
    void submit(std::unique_ptr<Engine>, bool knobOnly);
    void collect();                                         // builder thread: frees retired engines
    void process(double* x, int n, double rate);            // audio thread; waits for engines built for this rate
    void probe(std::atomic<float>* nets, int max) const;    // audio thread, once per block
    std::atomic<long> failures { 0 };
    std::atomic<int> swaps { 0 };
private:
    struct Slot { std::unique_ptr<Engine> e; bool knob = false; Slot* next = nullptr; };
    std::atomic<Slot*> pending { nullptr }, retired { nullptr };
    Slot* cur = nullptr; Slot* old = nullptr; int fade = 0, fadeLen = 1;
    void retire(Slot*); Slot* takeFor(double rate);
};

// Linear-phase half-band cascade: 1x, 2x, 4x or 8x.
class Oversampler {
public:
    void prepare(int factorLog2, int maxBlock);
    int up(const double* in, int n);                        // returns the oversampled count, in data()
    double* data() { return buf.data(); }
    void down(double* out, int n);
    double latency() const;                                 // in base-rate samples
    int factor() const { return 1 << stages; }
private:
    struct Half { std::vector<double> h, uz, dz; int up = 0, dp = 0; void init(int taps); };
    std::vector<Half> halves; std::vector<double> buf, tmp; int stages = 0;
};
} // namespace gcl
