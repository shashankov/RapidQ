#include "distribution/rapidq_exponential.h"

rapidq_exponential::rapidq_exponential(): p(1.0), distribution(1.0) {}

rapidq_exponential::rapidq_exponential(double p): p(p), distribution(p) {}

double rapidq_exponential::operator()(std::default_random_engine& urng) {
    if (p < 0) {
        return 0;
    }
    return distribution(urng);
}

void rapidq_exponential::set_param(const std::string& param) {
    p = std::stod(param);
    if (p >= 0) {
        distribution.param(std::exponential_distribution<double>(std::stod(param)).param());
    }
}

rapidq_exponential::~rapidq_exponential() {}
