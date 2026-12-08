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

class route_modifier_rr: public rapidq_module {
private:
    unsigned long total_packets_sent = 0;
    std::string module_name;
    unsigned module_id;
    std::vector<unsigned> routes;
    unsigned period;

    unsigned current_route;
    unsigned current_route_count;

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    virtual void start_of_simulation();
public:
    SC_HAS_PROCESS(route_modifier_rr);

    route_modifier_rr(sc_core::sc_module_name name, std::string module_id, std::vector<unsigned> routes, unsigned period = 1);
    ~route_modifier_rr();

    rapidq_simple_target_socket<route_modifier_rr> target;
    rapidq_simple_initiator_socket<route_modifier_rr> initiator;
};
