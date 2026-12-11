#include "signal_model.hpp"
#include "power_metrics.hpp"
#include "apfc_controller.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

double compute_effective_pf(double active_power_w, double net_reactive_var) {
    const double s_va = std::hypot(active_power_w, net_reactive_var);
    if (s_va < 1e-9) return 1.0;
    return std::clamp(active_power_w / s_va, -1.0, 1.0);
}

} // namespace

int main() {
    // 1. Base waveform configuration (50 Hz, 230 V RMS, 64 samples/cycle)
    WaveformConfig wave_cfg;
    wave_cfg.fundamental_freq_hz = 50.0;
    wave_cfg.sample_rate_hz = 3200.0;
    wave_cfg.num_samples = 320; // 5 cycles per measurement window

    // 2. APFC controller configuration (3 capacitor stages = 5.0 kVAR total)
    ApfcConfig apfc_cfg;
    apfc_cfg.target_pf = 0.95;
    apfc_cfg.pf_deadband = 0.02;
    apfc_cfg.min_dwell_s = 10.0;
    apfc_cfg.max_thd_i_percent = 30.0;
    apfc_cfg.stage_var_ratings = {1000.0, 2000.0, 2000.0};

    ApfcController ctrl(apfc_cfg);

    std::ofstream csv("apfc_simulation.csv");
    if (!csv.is_open()) {
        std::cerr << "Error: Could not open apfc_simulation.csv for writing.\n";
        return 1;
    }

    csv << "time_s,scenario,v_rms,i_rms,active_power_w,load_reactive_var,"
        << "cap_connected_var,net_reactive_var,uncompensated_pf,compensated_pf,"
        << "thd_i_percent,stage_0,stage_1,stage_2,thd_lockout\n";

    std::cout << std::fixed << std::setprecision(2);
    const double dt_s = 5.0;
    const int total_steps = 16; // 80 seconds total simulation

    for (int step_idx = 1; step_idx <= total_steps; ++step_idx) {
        const double t_s = step_idx * dt_s;
        std::string scenario;

        // Dynamic operating regimes across 80 seconds
        if (t_s <= 35.0) {
            scenario = "Heavy_Inductive_Load";
            wave_cfg.i_peak = 22.0;          // ~15.56 A RMS
            wave_cfg.i_phase_lag_rad = 0.7854; // ~45 deg lag (PF ~ 0.70)
            wave_cfg.i_harmonics = {{3, 0.10, 0.2}, {5, 0.07, -0.4}};
        } else if (t_s <= 60.0) {
            scenario = "Light_Load_Drop";
            wave_cfg.i_peak = 9.0;           // ~6.36 A RMS
            wave_cfg.i_phase_lag_rad = 0.45;   // ~25.8 deg lag
            wave_cfg.i_harmonics = {{3, 0.08, 0.2}, {5, 0.05, -0.4}};
        } else {
            scenario = "Severe_Harmonic_Distortion";
            wave_cfg.i_peak = 18.0;
            wave_cfg.i_phase_lag_rad = 0.65;
            wave_cfg.i_harmonics = {{3, 0.28, 0.1}, {5, 0.22, -0.3}, {7, 0.14, 0.5}};
        }

        // Generate synthetic AC window and compute uncompensated load metrics
        const SampledSignals sig = generate_ac_signals(wave_cfg);
        const PowerQualityMetrics pq = analyze_power_quality(
            sig.voltage_v, sig.current_a, wave_cfg.sample_rate_hz, wave_cfg.fundamental_freq_hz);

        // Compute net reactive power with currently connected capacitor stages
        const double cap_var_before = ctrl.total_connected_var();
        const double net_q_before = pq.reactive_power_var - cap_var_before;
        const double pf_before = compute_effective_pf(pq.active_power_w, net_q_before);

        // Step APFC controller
        ctrl.step(dt_s, pf_before, net_q_before, pq.thd_i_percent);
        const auto& st = ctrl.state();

        // Updated post-switching reactive power and compensated PF
        const double cap_var_after = ctrl.total_connected_var();
        const double net_q_after = pq.reactive_power_var - cap_var_after;
        const double pf_after = compute_effective_pf(pq.active_power_w, net_q_after);

        std::cout << "t=" << std::setw(2) << static_cast<int>(t_s) << "s"
                  << " | " << std::setw(26) << std::left << scenario << std::right
                  << " | PF_in=" << pq.power_factor
                  << " -> PF_out=" << pf_after
                  << " | CapVAR=" << std::setw(7) << cap_var_after
                  << " | THD_I=" << std::setw(5) << pq.thd_i_percent << "%"
                  << " | Lockout=" << (st.thd_lockout ? "YES" : "NO") << "\n";

        csv << std::fixed << std::setprecision(4)
            << t_s << "," << scenario << ","
            << pq.v_rms << "," << pq.i_rms << ","
            << pq.active_power_w << "," << pq.reactive_power_var << ","
            << cap_var_after << "," << net_q_after << ","
            << pq.power_factor << "," << pf_after << ","
            << pq.thd_i_percent << ","
            << (st.stage_on[0] ? 1 : 0) << ","
            << (st.stage_on[1] ? 1 : 0) << ","
            << (st.stage_on[2] ? 1 : 0) << ","
            << (st.thd_lockout ? 1 : 0) << "\n";
    }

    csv.close();
    std::cout << "\nSaved simulation log to apfc_simulation.csv\n";
    return 0;
}
