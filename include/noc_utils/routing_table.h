#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/simple_initiator_socket.h"
#include "tlm_utils/simple_target_socket.h"

#include <iostream>
#include <vector>
// using namespace std;

class routing_table: public faas_module {
private:
    std::vector<unsigned> table;
    unsigned crossbar_id, noc_id;

    void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
public:
    SC_HAS_PROCESS(routing_table);

    routing_table(sc_core::sc_module_name name, std::vector<unsigned> table, unsigned noc_id, unsigned crossbar_id);
    ~routing_table();

    tlm_utils::simple_target_socket<routing_table> target;
    tlm_utils::simple_initiator_socket<routing_table> initiator;
};
