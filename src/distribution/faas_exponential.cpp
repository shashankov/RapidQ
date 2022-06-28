#include "distribution/faas_exponential.h"

faas_exponential::faas_exponential(): p(1.0), distribution(1.0) {}

faas_exponential::faas_exponential(double p): p(p), distribution(p) {}

double faas_exponential::operator()(std::default_random_engine& urng) {
    if (p < 0) {
        return 0;
    }
    return distribution(urng);
}

void faas_exponential::set_param(const std::string& param) {
    p = std::stod(param);
    if (p >= 0) {
        distribution.param(std::exponential_distribution<double>(std::stod(param)).param());
    }
}

faas_exponential::~faas_exponential() {}
