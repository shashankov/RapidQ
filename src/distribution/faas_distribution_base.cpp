#include "faas_distribution.h"
#include <iostream>

faas_distribution_base::~faas_distribution_base() {};

faas_distribution_base::type faas_distribution_base::get_type(const std::string& type_str) {
    if (type_str == "constant") {
        return faas_distribution_base::type::CONSTANT;
    } else if (type_str == "exponential") {
        return faas_distribution_base::type::EXPONENTIAL;
    } else if (type_str == "on_off") {
        return faas_distribution_base::type::ON_OFF;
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
        case faas_distribution_base::type::ON_OFF: {
            faas_on_off* tmp = new faas_on_off();
            tmp->set_param(param);
            return tmp;
        }
        case faas_distribution_base::type::ERROR:
            throw(std::runtime_error("Unknown distribution type: " + type_str));
            return nullptr;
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
        case faas_distribution_base::type::ON_OFF:
            return new faas_on_off;
        default:
            return nullptr;
    }
}