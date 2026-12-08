#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
#include "noc_utils/router.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <deque>
// using namespace std;

class double_ring: public rapidq_module {
    std::deque<router> routers;

    void end_of_elaboration();
    void start_of_simulation();

    unsigned depth;
    Agraph_t *sub_graph;

public:
    double_ring(sc_core::sc_module_name name, unsigned num_routers = 2,
        unsigned buffer_capacity = -1, double delay = -1);
    ~double_ring();

    // Using deque since vector requires a copy constructor which is deleted
    // for the systemc sockets. Deques also provide constant time random access.
    sc_vector<rapidq_target_socket<>> targets;
    sc_vector<rapidq_initiator_socket<>> initiators;
    sc_vector<sc_core::sc_out<bool>> buffer_full;

    sc_vector<sc_core::sc_signal<bool, SC_MANY_WRITERS>> buffer_full_signals;
};
