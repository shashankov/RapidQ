#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
#include "fifo.h"
#include "server.h"
#include "noc_utils/crossbar.h"
#include "noc_utils/routing_table.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <deque>
// using namespace std;

class router: public rapidq_module {
    std::deque<fifo> input_buffers;
    std::deque<routing_table> routing_tables;
    std::deque<server> delay_elements;
    crossbar crossbar_switch;

    unsigned depth;
    void end_of_elaboration();
    void start_of_simulation();

    Agraph_t *sub_graph;

    void packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay);

public:
    router(sc_core::sc_module_name name, unsigned noc_id,
        std::vector<unsigned> table, unsigned num_inputs = 2,
        unsigned num_outputs = 2, unsigned buffer_capacity = -1,
        double delay = -1);
    ~router();

    // Using deque since vector requires a copy constructor which is deleted
    // for the systemc sockets. Deques also provide constant time random access.
    sc_vector<rapidq_target_socket<>> targets;
    sc_vector<rapidq_initiator_socket<>> initiators;
    sc_vector<sc_core::sc_out<bool>> buffer_full;
};
