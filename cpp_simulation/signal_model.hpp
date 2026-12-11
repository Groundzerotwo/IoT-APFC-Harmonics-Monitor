#ifndef SIGNAL_MODEL_HPP
#define SIGNAL_MODEL_HPP

#include <vector>

struct HarmonicComponent {
    int order;            // e.g., 3, 5, 7
    double amplitude_ratio; // Relative to fundamental amplitude (e.g., 0.15 = 15%)
    double phase_rad;     // Phase offset in radians
};

struct WaveformConfig {
    double fundamental_freq_hz = 50.0;
    double sample_rate_hz = 3200.0;   // 64 samples/cycle at 50 Hz
    int num_samples = 256;            // 4 full cycles
    double v_peak = 325.269;          // ~230 V RMS (230 * sqrt(2))
    double i_peak = 14.142;           // ~10 A RMS (10 * sqrt(2))
    double i_phase_lag_rad = 0.5236;  // ~30 deg lagging current
    std::vector<HarmonicComponent> v_harmonics;
    std::vector<HarmonicComponent> i_harmonics;
};

struct SampledSignals {
    std::vector<double> time_s;
    std::vector<double> voltage_v;
    std::vector<double> current_a;
};

SampledSignals generate_ac_signals(const WaveformConfig& cfg);

#endif
