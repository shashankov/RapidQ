#pragma once

#include "rapidq_distribution_base.h"

class rapidq_exponential: public rapidq_distribution_base {
    double p;
    std::exponential_distribution<double> distribution;

public:
    rapidq_exponential();
    rapidq_exponential(double p);
    ~rapidq_exponential();

    double operator()(std::default_random_engine& urng);

    void set_param(const std::string& param);
};
