#include "power_metrics.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr double TWO_PI = 6.28318530717958647692;
}

double compute_rms(const std::vector<double>& samples) {
    if (samples.empty()) return 0.0;
    double sum_sq = 0.0;
    for (double x : samples) {
        sum_sq += x * x;
    }
    return std::sqrt(sum_sq / static_cast<double>(samples.size()));
}

// Single-bin Fourier amplitude estimate at harmonic_order * fundamental_hz
double compute_harmonic_amplitude(const std::vector<double>& samples,
                                  double sample_rate_hz,
                                  double fundamental_hz,
                                  int harmonic_order) {
    const int n_total = static_cast<int>(samples.size());
    if (n_total == 0 || sample_rate_hz <= 0.0 || harmonic_order < 1) return 0.0;

    const double freq = fundamental_hz * static_cast<double>(harmonic_order);
    const double dt = 1.0 / sample_rate_hz;

    double sum_re = 0.0;
    double sum_im = 0.0;
    for (int n = 0; n < n_total; ++n) {
        const double angle = TWO_PI * freq * (n * dt);
        sum_re += samples[n] * std::cos(angle);
        sum_im -= samples[n] * std::sin(angle);
    }

    // Peak amplitude approximation for coherent/near-coherent window
    return (2.0 / static_cast<double>(n_total)) * std::hypot(sum_re, sum_im);
}

PowerQualityMetrics analyze_power_quality(const std::vector<double>& voltage_v,
                                          const std::vector<double>& current_a,
                                          double sample_rate_hz,
                                          double fundamental_hz,
                                          int max_harmonic) {
    PowerQualityMetrics m;
    const std::size_t n = std::min(voltage_v.size(), current_a.size());
    if (n == 0) return m;

    double p_sum = 0.0;
    for (std::size_t k = 0; k < n; ++k) {
        p_sum += voltage_v[k] * current_a[k];
    }

    m.v_rms = compute_rms(voltage_v);
    m.i_rms = compute_rms(current_a);
    m.active_power_w = p_sum / static_cast<double>(n);
    m.apparent_power_va = m.v_rms * m.i_rms;

    const double q_mag = (m.apparent_power_va > std::abs(m.active_power_w))
        ? std::sqrt((m.apparent_power_va * m.apparent_power_va) - (m.active_power_w * m.active_power_w))
        : 0.0;

    // Approximate phase angle sign using quadrature cross-correlation: v(t) * i(t - quarter_cycle)
    const double effective_sr = (sample_rate_hz > 0.0) ? sample_rate_hz : 3200.0;
    const int quarter_shift = std::max(1, static_cast<int>(std::llround(effective_sr / (4.0 * fundamental_hz))));
    double sin_corr = 0.0;
    for (int k = quarter_shift; k < static_cast<int>(n); ++k) {
        sin_corr += voltage_v[static_cast<std::size_t>(k)] * current_a[static_cast<std::size_t>(k - quarter_shift)];
    }

    // Positive reactive power = lagging/inductive load; negative = leading/capacitive
    m.reactive_power_var = (sin_corr < 0.0) ? q_mag : -q_mag;
    m.power_factor = (m.apparent_power_va > 1e-9)
        ? std::clamp(m.active_power_w / m.apparent_power_va, -1.0, 1.0)
        : 0.0;

    // THD calculation for voltage and current
    const double v1 = compute_harmonic_amplitude(voltage_v, sample_rate_hz, fundamental_hz, 1);
    const double i1 = compute_harmonic_amplitude(current_a, sample_rate_hz, fundamental_hz, 1);

    double v_harm_sq = 0.0;
    double i_harm_sq = 0.0;
    for (int h = 2; h <= max_harmonic; ++h) {
        const double vh = compute_harmonic_amplitude(voltage_v, sample_rate_hz, fundamental_hz, h);
        const double ih = compute_harmonic_amplitude(current_a, sample_rate_hz, fundamental_hz, h);
        v_harm_sq += vh * vh;
        i_harm_sq += ih * ih;
    }

    m.thd_v_percent = (v1 > 1e-9) ? (std::sqrt(v_harm_sq) / v1) * 100.0 : 0.0;
    m.thd_i_percent = (i1 > 1e-9) ? (std::sqrt(i_harm_sq) / i1) * 100.0 : 0.0;

    return m;
}
