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

class crossbar: public rapidq_module {
protected:
    unsigned long* total_packets_sent;
    sc_mutex *send_mutex;

    sc_time *next_free_time;

    void packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay);
    void start_of_simulation();
public:
    crossbar(sc_core::sc_module_name name);
    ~crossbar();

    rapidq_multi_passthrough_target_socket<crossbar> targets;
    rapidq_multi_passthrough_initiator_socket<crossbar> initiators;
};
