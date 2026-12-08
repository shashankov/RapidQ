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

class socket_monitor: public rapidq_module {
private:
    unsigned long total_packets_sent = 0;
    recorder transport_recorder;

    std::string recorder_msg(sc_time start_time, tlm::tlm_generic_payload& trans);

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

    void start_of_simulation();
    void end_of_simulation();

public:
    SC_HAS_PROCESS(socket_monitor);

    socket_monitor(sc_core::sc_module_name name);
    ~socket_monitor();

    rapidq_simple_target_socket<socket_monitor> target;
    rapidq_simple_initiator_socket<socket_monitor> initiator;
};
