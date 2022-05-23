#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/multi_passthrough_target_socket.h"
#include "tlm_utils/simple_initiator_socket.h"

#include <iostream>
#include <deque>
// using namespace std;

class merge: public faas_module {
protected:
    unsigned long* total_packets_received;
    
    sc_mutex send_mutex; 
    sc_core::sc_time next_free_time = SC_ZERO_TIME;

    void start_of_simulation();

    virtual void packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay);

public:

    merge(sc_core::sc_module_name name);
    ~merge();

    tlm_utils::simple_initiator_socket<merge> initiator;
    tlm_utils::multi_passthrough_target_socket<merge> targets;
};
