#ifndef APFC_CONTROLLER_HPP
#define APFC_CONTROLLER_HPP

#include <vector>

struct ApfcConfig {
    double target_pf = 0.95;
    double pf_deadband = 0.02;         // No action within [target_pf - deadband, target_pf + deadband]
    double min_dwell_s = 10.0;         // Minimum seconds between relay switching actions
    double max_thd_i_percent = 30.0;   // Lock out capacitor switching if current THD exceeds this
    std::vector<double> stage_var_ratings; // e.g., {2500.0, 5000.0, 5000.0}
};

struct ApfcState {
    std::vector<bool> stage_on;
    double elapsed_since_switch_s = 999.0;
    bool thd_lockout = false;
    int last_switched_stage = -1;
};

class ApfcController {
public:
    explicit ApfcController(const ApfcConfig& cfg);

    void step(double dt_s,
              double current_pf,
              double reactive_power_var,
              double thd_i_percent);

    const ApfcState& state() const { return state_; }
    double total_connected_var() const;

private:
    ApfcConfig cfg_;
    ApfcState state_;
};

#endif
