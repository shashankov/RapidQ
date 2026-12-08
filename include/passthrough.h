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

class passthrough: public rapidq_module {
private:
    unsigned long total_packets_sent = 0;

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

    void start_of_simulation();
    void end_of_simulation();

public:
    SC_HAS_PROCESS(passthrough);

    passthrough(sc_core::sc_module_name name);
    ~passthrough();

    rapidq_simple_target_socket<passthrough> target;
    rapidq_simple_initiator_socket<passthrough> initiator;
};
