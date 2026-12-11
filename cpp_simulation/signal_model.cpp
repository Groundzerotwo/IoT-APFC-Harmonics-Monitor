#include "signal_model.hpp"
#include <cmath>

namespace {
constexpr double TWO_PI = 6.28318530717958647692;
}

SampledSignals generate_ac_signals(const WaveformConfig& cfg) {
    SampledSignals out;
    out.time_s.reserve(cfg.num_samples);
    out.voltage_v.reserve(cfg.num_samples);
    out.current_a.reserve(cfg.num_samples);

    const double dt = (cfg.sample_rate_hz > 0.0) ? (1.0 / cfg.sample_rate_hz) : (1.0 / 3200.0);
    const double w0 = TWO_PI * cfg.fundamental_freq_hz;

    for (int n = 0; n < cfg.num_samples; ++n) {
        const double t = n * dt;
        const double theta = w0 * t;

        double v = cfg.v_peak * std::sin(theta);
        for (const auto& h : cfg.v_harmonics) {
            v += (cfg.v_peak * h.amplitude_ratio) * std::sin(h.order * theta + h.phase_rad);
        }

        double i = cfg.i_peak * std::sin(theta - cfg.i_phase_lag_rad);
        for (const auto& h : cfg.i_harmonics) {
            i += (cfg.i_peak * h.amplitude_ratio) * std::sin(h.order * theta - cfg.i_phase_lag_rad + h.phase_rad);
        }

        out.time_s.push_back(t);
        out.voltage_v.push_back(v);
        out.current_a.push_back(i);
    }

    return out;
}
