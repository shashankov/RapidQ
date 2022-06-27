#include "distribution/faas_exponential.h"

faas_exponential::faas_exponential(double p): distribution(p) {}

double faas_exponential::operator()(std::default_random_engine& urng) {
    return distribution(urng);
}

void faas_exponential::set_param(std::string param) {
    distribution.param(std::exponential_distribution<double>(atof(param.c_str())).param());
}

faas_exponential::~faas_exponential() {}