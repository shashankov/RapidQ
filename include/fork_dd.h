#pragma once

#include "fork.h"

// fork with discrete distribution based routing
class fork_dd: public fork {
private:
    property_unrecorded<std::list<float>> probabilities;

    std::default_random_engine generator;
    std::discrete_distribution<unsigned> *distribution;

    void create_distribution();
    int set_property(std::string name, std::string value);

    virtual void start_of_simulation();

    unsigned get_socket();

public:
    SC_HAS_PROCESS(fork_dd);

    fork_dd(sc_core::sc_module_name name, unsigned num_sockets = 2, std::list<float> probabilities = {0.5, 0.5});
};
