#include "faas_distribution.h"

faas_distribution_base::~faas_distribution_base() {};

faas_distribution_base::type faas_distribution_base::get_type(const std::string& type_str) {
    if (type_str == "constant") {
        return faas_distribution_base::type::CONSTANT;
    } else if (type_str == "exponential") {
        return faas_distribution_base::type::EXPONENTIAL;
    } else {
        return faas_distribution_base::type::ERROR;
    }
}

faas_distribution_base* faas_distribution_base::create_distribution(const std::string& type_str, const std::string& param) {
    faas_distribution_base::type type = faas_distribution_base::get_type(type_str);
    switch(type) {
        case faas_distribution_base::type::CONSTANT:
            return new faas_constant(atof(param.c_str()));
        case faas_distribution_base::type::EXPONENTIAL:
            return new faas_exponential(atof(param.c_str()));
        default:
            return nullptr;
    }
}

faas_distribution_base* faas_distribution_base::create_distribution(const std::string& type_str) {
    faas_distribution_base::type type = faas_distribution_base::get_type(type_str);
    switch(type) {
        case faas_distribution_base::type::CONSTANT:
            return new faas_constant;
        case faas_distribution_base::type::EXPONENTIAL:
            return new faas_exponential;
        default:
            return nullptr;
    }
}