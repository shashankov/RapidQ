#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
#include "fifo.h"
#include "server.h"
#include "noc_utils/crossbar.h"
#include "noc_utils/routing_table.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/simple_initiator_socket.h"
#include "tlm_utils/simple_target_socket.h"

#include <iostream>
#include <deque>
// using namespace std;

class router: public faas_module {
    std::deque<fifo> input_buffers;
    std::deque<routing_table> routing_tables;
    std::deque<server> delay_elements;
    crossbar crossbar_switch;

    void packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay);

public:
    router(sc_core::sc_module_name name, unsigned noc_id, 
        std::vector<unsigned> table, unsigned num_inputs = 2, 
        unsigned num_outputs = 2, unsigned buffer_capacity = -1, 
        double delay = -1);
    ~router();

    // Using deque since vector requires a copy constructor which is deleted
    // for the systemc sockets. Deques also provide constant time random access.
    sc_vector<tlm::tlm_target_socket<>> targets;
    sc_vector<tlm::tlm_initiator_socket<>> initiators;
    sc_vector<sc_core::sc_signal<bool, SC_MANY_WRITERS>> buffer_full;

};
