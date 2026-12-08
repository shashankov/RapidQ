#include "rapidq_distribution.h"
#include <iostream>

rapidq_distribution_base::~rapidq_distribution_base() {};

rapidq_distribution_base::type rapidq_distribution_base::get_type(const std::string& type_str) {
    if (type_str == "constant") {
        return rapidq_distribution_base::type::CONSTANT;
    } else if (type_str == "exponential") {
        return rapidq_distribution_base::type::EXPONENTIAL;
    } else if (type_str == "on_off") {
        return rapidq_distribution_base::type::ON_OFF;
    } else {
        return rapidq_distribution_base::type::ERROR;
    }
}

rapidq_distribution_base* rapidq_distribution_base::create_distribution(const std::string& type_str, const std::string& param) {
    rapidq_distribution_base::type type = rapidq_distribution_base::get_type(type_str);
    switch(type) {
        case rapidq_distribution_base::type::CONSTANT:
            return new rapidq_constant(atof(param.c_str()));
        case rapidq_distribution_base::type::EXPONENTIAL:
            return new rapidq_exponential(atof(param.c_str()));
        case rapidq_distribution_base::type::ON_OFF: {
            rapidq_on_off* tmp = new rapidq_on_off();
            tmp->set_param(param);
            return tmp;
        }
        case rapidq_distribution_base::type::ERROR:
            throw(std::runtime_error("Unknown distribution type: " + type_str));
            return nullptr;
        default:
            return nullptr;
    }
}

rapidq_distribution_base* rapidq_distribution_base::create_distribution(const std::string& type_str) {
    rapidq_distribution_base::type type = rapidq_distribution_base::get_type(type_str);
    switch(type) {
        case rapidq_distribution_base::type::CONSTANT:
            return new rapidq_constant;
        case rapidq_distribution_base::type::EXPONENTIAL:
            return new rapidq_exponential;
        case rapidq_distribution_base::type::ON_OFF:
            return new rapidq_on_off;
        default:
            return nullptr;
    }
}