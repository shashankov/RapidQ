#pragma once

#include <random>
#include <cstring>

class faas_distribution_base {
public:
    virtual void set_param(std::string param) = 0;
    virtual double operator()(std::default_random_engine& urng) = 0;
    virtual ~faas_distribution_base() = 0;
};
