#pragma once

#include "rapidq_distribution_base.h"

class rapidq_on_off: public rapidq_distribution_base {
    enum class state {
        ON,
        OFF
    };
    state current_state = state::OFF;
    unsigned count = 0;

    double lambda_h = 0, lambda_l = 0, p_h = 0, p_l = 0;
    std::exponential_distribution<double> distribution_lh, distribution_ll; 
    std::geometric_distribution<unsigned> distribution_h, distribution_l;

    void report_average_rate();

public:
    rapidq_on_off();
    rapidq_on_off(double lambda_h, double lambda_l, double alpha_h, double alpha_l);
    ~rapidq_on_off();

    double operator()(std::default_random_engine& urng);

    void set_param(const std::string& params);
};
