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
// using namespace std;

template <unsigned bus_width = 512>
class socket_monitor: public faas_module {
private:
    unsigned long total_packets_sent = 0;
    recorder transport_recorder;

    std::string recorder_msg(sc_time start_time, tlm::tlm_generic_payload& trans) {        
        char msg[256]; 
        sprintf(msg, "%E", start_time.to_seconds());

        return msg; 
    }

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
        MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
            << " delay = " << delay << std::endl;

        // Simple pass through without content modification
        sc_time start_time = delay + sc_time_stamp();
        initiator->b_transport(trans, delay);  // Blocking transport call

        // Not checking for response validity here
        // Responsibilty is delegated to the initiator

        total_packets_sent++;

        transport_recorder.record_event(sc_time_stamp() + delay, recorder_msg(start_time, trans));
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }

public:
    SC_HAS_PROCESS(socket_monitor);

    socket_monitor(sc_core::sc_module_name name)
    : faas_module(name)
    , transport_recorder(file_prefix, "transport", SC_FULL) 
    , target("target")
    , initiator("initiator") {
        MODEL_REPORT(SC_HIGH) << "Constructing socket monitor module" << std::endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_MONITOR, this);
        
        target.register_b_transport(this, &socket_monitor::packet_received);
    }

    tlm_utils::simple_target_socket<socket_monitor, bus_width> target;
    tlm_utils::simple_initiator_socket<socket_monitor, bus_width> initiator;
};
