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
#include <random>
// using namespace std;

class clocked_sink: public faas_module {
private:
    property<double> throughput;
    sc_clock *clk_in_interface;

    std::default_random_engine generator;
    std::geometric_distribution<int> *distribution;

    unsigned long total_packets_received = 0;
    sc_core::sc_time next_free_time = SC_ZERO_TIME;

    virtual void start_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

public:
    SC_HAS_PROCESS(clocked_sink);

    clocked_sink(sc_module_name name, double throughput = 2);
    ~clocked_sink();

    // clock interface providing a reference clock that is used for timing annotations inside the model functionality
    sc_core::sc_in<bool> clk_in;
    sc_core::sc_in<bool> rst_in;
    tlm_utils::simple_target_socket<clocked_sink> socket;
};
