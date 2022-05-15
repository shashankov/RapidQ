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
#include <queue>
// using namespace std;

class fifo: public faas_module {
private:
    property<unsigned long> fifo_capacity;
    recorder occupancy_recorder;

    sc_event not_empty, not_full;

    std::queue<tlm::tlm_generic_payload*> pkt_fifo;
    sc_mutex queue_mutex;

    void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

    sc_core::sc_time prev_event_time = SC_ZERO_TIME;
    double occupancy_area = 0;

    void send_process();

    void end_of_simulation();

public:
    SC_HAS_PROCESS(fifo);

    fifo(sc_core::sc_module_name name, long fifo_capacity = -1);
    ~fifo();

    sc_core::sc_out<bool> full;
    tlm_utils::simple_target_socket<fifo> target;
    tlm_utils::simple_initiator_socket<fifo> initiator;
};
