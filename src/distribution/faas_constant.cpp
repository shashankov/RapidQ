#include "distribution/faas_constant.h"

faas_constant::faas_constant(): constant(1.0) {}

faas_constant::faas_constant(double p): constant(1.0/p) {}

double faas_constant::operator()(std::default_random_engine& urng) {
    return std::max(constant, 0.0);
}

void faas_constant::set_param(const std::string& param) {
    constant = 1.0/atof(param.c_str());
}

faas_constant::~faas_constant() {}