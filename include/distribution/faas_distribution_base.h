#pragma once

#include <random>
#include <cstring>

class faas_distribution_base {
    enum class type {
        ERROR,
        CONSTANT,
        EXPONENTIAL,
        ON_OFF
    };

public:
    static type get_type(const std::string& type_str);
    static faas_distribution_base* create_distribution(const std::string& type_str, const std::string& param);
    static faas_distribution_base* create_distribution(const std::string& type_str);

    virtual void set_param(const std::string& param) = 0;
    virtual double operator()(std::default_random_engine& urng) = 0;
    virtual ~faas_distribution_base() = 0;
};
