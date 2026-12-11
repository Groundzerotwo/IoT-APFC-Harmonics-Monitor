#ifndef POWER_METRICS_HPP
#define POWER_METRICS_HPP

#include <vector>

struct PowerQualityMetrics {
    double v_rms = 0.0;
    double i_rms = 0.0;
    double active_power_w = 0.0;
    double apparent_power_va = 0.0;
    double reactive_power_var = 0.0;
    double power_factor = 0.0;     // Signed: positive for inductive/lagging, negative for capacitive/leading
    double thd_v_percent = 0.0;
    double thd_i_percent = 0.0;
};

double compute_rms(const std::vector<double>& samples);
double compute_harmonic_amplitude(const std::vector<double>& samples,
                                  double sample_rate_hz,
                                  double fundamental_hz,
                                  int harmonic_order);
PowerQualityMetrics analyze_power_quality(const std::vector<double>& voltage_v,
                                          const std::vector<double>& current_a,
                                          double sample_rate_hz,
                                          double fundamental_hz = 50.0,
                                          int max_harmonic = 15);

#endif
