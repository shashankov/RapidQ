#pragma once

#include "faas_distribution_base.h"

class faas_exponential: public faas_distribution_base {
    std::exponential_distribution<double> distribution;

public:
    faas_exponential(double p);
    ~faas_exponential();

    double operator()(std::default_random_engine& urng);

    void set_param(std::string param);
};