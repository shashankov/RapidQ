#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <vector>
// using namespace std;

class route_modifier: public rapidq_module {
private:
    unsigned long total_packets_sent = 0;
    std::unordered_map<unsigned, unsigned> processed_routes;
    std::vector<std::pair<std::string, unsigned>> *routes;

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    virtual void start_of_simulation();
public:
    SC_HAS_PROCESS(route_modifier);

    route_modifier(sc_core::sc_module_name name, std::vector<std::pair<std::string, unsigned>> routes);
    ~route_modifier();

    rapidq_simple_target_socket<route_modifier> target;
    rapidq_simple_initiator_socket<route_modifier> initiator;
};
