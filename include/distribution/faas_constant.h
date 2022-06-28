#pragma once

#include "faas_distribution_base.h"

class faas_constant: public faas_distribution_base {
    double constant;

public:
    faas_constant();
    faas_constant(double p);
    ~faas_constant();

    double operator()(std::default_random_engine& urng);

    void set_param(const std::string& param);
};