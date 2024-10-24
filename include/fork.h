#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "faas_sockets.h"

#include <iostream>
// using namespace std;

class fork: public faas_module {
protected:
    std::deque<recorder> counters;
    unsigned long* total_packets_sent;

    virtual unsigned get_socket() = 0;
    virtual void start_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

public:

    fork(sc_core::sc_module_name name, unsigned num_sockets = 2);

    faas_simple_target_socket<fork> target;
    faas_multi_passthrough_initiator_socket<fork> initiators;
    sc_core::sc_in<bool>* blocked_sockets;
};
