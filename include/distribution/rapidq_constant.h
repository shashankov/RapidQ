#pragma once

#include "rapidq_distribution_base.h"

class rapidq_constant: public rapidq_distribution_base {
    double constant;

public:
    rapidq_constant();
    rapidq_constant(double p);
    ~rapidq_constant();

    double operator()(std::default_random_engine& urng);

    void set_param(const std::string& param);
};