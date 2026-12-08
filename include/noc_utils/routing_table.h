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

class routing_table: public rapidq_module {
private:
    std::vector<unsigned> table;
    unsigned crossbar_id, noc_id;

    void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void start_of_simulation();
public:
    SC_HAS_PROCESS(routing_table);

    routing_table(sc_core::sc_module_name name, std::vector<unsigned> table, unsigned noc_id, unsigned crossbar_id);
    ~routing_table();

    rapidq_simple_target_socket<routing_table> target;
    rapidq_simple_initiator_socket<routing_table> initiator;
};
