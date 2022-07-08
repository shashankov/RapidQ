#pragma once

#include "faas_distribution_base.h"

class faas_on_off: public faas_distribution_base {
    enum class state {
        ON,
        OFF
    };
    state current_state;
    unsigned count;

    double lambda_h, lambda_l, p_h, p_l;
    std::exponential_distribution<double> distribution_lh, distribution_ll; 
    std::geometric_distribution<unsigned> distribution_h, distribution_l;

    void report_average_rate();

public:
    faas_on_off();
    faas_on_off(double lambda_h, double lambda_l, double alpha_h, double alpha_l);
    ~faas_on_off();

    double operator()(std::default_random_engine& urng);

    void set_param(const std::string& params);
};
