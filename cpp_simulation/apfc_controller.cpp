#include "apfc_controller.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>

ApfcController::ApfcController(const ApfcConfig& cfg)
    : cfg_(cfg) {
    state_.stage_on.assign(cfg_.stage_var_ratings.size(), false);
}

double ApfcController::total_connected_var() const {
    double total = 0.0;
    for (std::size_t i = 0; i < cfg_.stage_var_ratings.size(); ++i) {
        if (state_.stage_on[i]) {
            total += cfg_.stage_var_ratings[i];
        }
    }
    return total;
}

void ApfcController::step(double dt_s,
                          double current_pf,
                          double reactive_power_var,
                          double thd_i_percent) {
    state_.elapsed_since_switch_s += std::max(0.0, dt_s);
    state_.last_switched_stage = -1;

    // Harmonic guard: trip/open stages if severe harmonic distortion is present
    if (thd_i_percent > cfg_.max_thd_i_percent) {
        state_.thd_lockout = true;
        for (std::size_t i = 0; i < state_.stage_on.size(); ++i) {
    state_.stage_on[i] = false;
}

        return;
    } else if (thd_i_percent <= cfg_.max_thd_i_percent * 0.85) {
        state_.thd_lockout = false;
    }

    if (state_.thd_lockout) {
        return;
    }

    // Respect relay dwell timer
    if (state_.elapsed_since_switch_s < cfg_.min_dwell_s) {
        return;
    }

    const double low_pf_threshold = cfg_.target_pf - cfg_.pf_deadband;
    const double high_pf_threshold = std::min(1.0, cfg_.target_pf + cfg_.pf_deadband + 0.03);

    // Need more reactive compensation (lagging / low PF)
    if (current_pf < low_pf_threshold && reactive_power_var > 0.0) {
        for (std::size_t i = 0; i < state_.stage_on.size(); ++i) {
            if (!state_.stage_on[i]) {
                state_.stage_on[i] = true;
                state_.last_switched_stage = static_cast<int>(i);
                state_.elapsed_since_switch_s = 0.0;
                break;
            }
        }
    }
    // Over-compensated (PF pushed too high / leading)
    else if (current_pf > high_pf_threshold || reactive_power_var < -50.0) {
        for (int i = static_cast<int>(state_.stage_on.size()) - 1; i >= 0; --i) {
            if (state_.stage_on[i]) {
                state_.stage_on[i] = false;
                state_.last_switched_stage = i;
                state_.elapsed_since_switch_s = 0.0;
                break;
            }
        }
    }
}
