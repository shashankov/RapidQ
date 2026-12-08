#include "distribution/rapidq_on_off.h"
#include "trace.h"
#include <iostream>
#include <list> 

void rapidq_on_off::report_average_rate() {
    std::cout << "On/Off Distribution Average Rate: " 
         << (1/p_h + 1/p_l - 2)/((1/p_h - 1)/lambda_h + (1/p_l - 1)/lambda_l) 
         << std::endl;
}

rapidq_on_off::rapidq_on_off() : current_state(state::OFF), count(0) {};

rapidq_on_off::rapidq_on_off(double lambda_h, double lambda_l, double alpha_h, 
    double alpha_l)
    : lambda_h(lambda_h), lambda_l(lambda_l)
    , p_h(alpha_h/(alpha_h + lambda_h)), p_l(alpha_l/(alpha_l + lambda_l))
    , distribution_lh(lambda_h), distribution_ll(lambda_l)
    , distribution_h(p_h), distribution_l(p_l) {
    
    current_state = state::OFF;
    count = 0;
}

double rapidq_on_off::operator()(std::default_random_engine& urng) {
    while(count == 0) {
        if(current_state == state::ON) {
            current_state = state::OFF;
            count = distribution_l(urng);
        } else {
            current_state = state::ON;
            count = distribution_h(urng);
        }
    }

    count--;
    if(current_state == state::ON) {
        return distribution_lh(urng);
    } else {
        return distribution_ll(urng);
    }
}

void rapidq_on_off::set_param(const std::string& params) {
    std::list<double> values = trace::read_double_csv_util(params);
    if(values.size() != 4) {
        std::cerr << "rapidq_on_off::set_param: invalid parameter string" << std::endl;
        return;
    }

    auto it = values.begin();
    lambda_h = *it++;
    distribution_lh = std::exponential_distribution<double>(lambda_h);
    lambda_l = *it++;
    distribution_ll = std::exponential_distribution<double>(lambda_l);
    p_h = *it/(*it + lambda_h); it++;
    distribution_h = std::geometric_distribution<unsigned>(p_h);
    p_l = *it/(*it + lambda_l);
    distribution_l = std::geometric_distribution<unsigned>(p_l);

    current_state = state::OFF;
    count = 0;

    // std::cout << lambda_h << " " << lambda_l << " " <<  p_h << " " << p_l << std::endl;

    report_average_rate();
}

rapidq_on_off::~rapidq_on_off() {}
