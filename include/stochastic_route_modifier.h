#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "faas_sockets.h"

#include <iostream>
#include <vector>
// using namespace std;

class stochastic_route_modifier: public faas_module {
private:
    unsigned long total_packets_sent = 0;
    std::string module_name;
    unsigned module_id = 0;
    std::vector<unsigned> routes;
    std::list<float> probabilities;

    std::discrete_distribution<unsigned> *distribution = nullptr;

    void create_distribution();
    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    virtual void start_of_simulation();
public:
    SC_HAS_PROCESS(stochastic_route_modifier);

    stochastic_route_modifier(sc_core::sc_module_name name, std::string module_id, std::vector<unsigned> routes, std::list<float> probabilities = {});
    ~stochastic_route_modifier();

    faas_simple_target_socket<stochastic_route_modifier> target;
    faas_simple_initiator_socket<stochastic_route_modifier> initiator;
};
