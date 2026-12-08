#include "distribution/rapidq_constant.h"

rapidq_constant::rapidq_constant(): constant(1.0) {}

rapidq_constant::rapidq_constant(double p): constant(1.0/p) {}

double rapidq_constant::operator()(std::default_random_engine& urng) {
    return std::max(constant, 0.0);
}

void rapidq_constant::set_param(const std::string& param) {
    constant = 1.0/atof(param.c_str());
}

rapidq_constant::~rapidq_constant() {}