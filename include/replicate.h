#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
// using namespace std;

class replicate: public rapidq_module {
protected:
    unsigned long* total_packets_sent;

    virtual void start_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

public:

    replicate(sc_core::sc_module_name name, unsigned num_sockets = 2);
    ~replicate();

    rapidq_simple_target_socket<replicate> target;
    rapidq_multi_passthrough_initiator_socket<replicate> initiators;
    sc_core::sc_in<bool>* blocked_sockets;
};
