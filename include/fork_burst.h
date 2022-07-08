#pragma once

#include "fork.h"

// fork with discrete distribution based routing
class fork_burst: public fork {
private:
    property_unrecorded<std::list<float>> probabilities;

    std::default_random_engine generator;
    std::geometric_distribution<unsigned> *distributions;

    void create_distribution();
    int set_property(std::string name, std::string value);

    virtual void start_of_simulation();

    unsigned current_socket;
    unsigned burst_count;
    unsigned get_socket();

public:
    SC_HAS_PROCESS(fork_burst);

    fork_burst(sc_core::sc_module_name name, unsigned num_sockets = 2, std::list<float> probabilities = {0.5, 0.5});
};
