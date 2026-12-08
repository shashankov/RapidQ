#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <list>
#include <random>

class clocked_source: public rapidq_module {
private:
    friend class trace;

    property<double> throughput;
    property<unsigned long> max_count;
    property<unsigned int> avg_window;

    sc_clock *clk_in_interface = nullptr;

    std::geometric_distribution<int> *distribution = nullptr;

    recorder throughput_recorder;
    recorder latency_recorder;
    std::list<sc_core::sc_time> delay_log;

    unsigned long total_packets_sent = 0;
    unsigned long total_packets_dropped = 0;
    sc_core::sc_time current_time = SC_ZERO_TIME;

    void update_packets_sent(sc_time curr_time, sc_time delay);

    void create_distribution();

    virtual void start_of_simulation();
    virtual void end_of_simulation();

    int set_property(std::string name, std::string value);

    void thread_process();

public:
    SC_HAS_PROCESS(clocked_source);

    clocked_source(sc_core::sc_module_name name, double throughput = 1,
        unsigned long max_count = -1, unsigned int avg_window = 10);
    ~clocked_source();

    // clock interface providing a reference clock that is used for timing annotations inside the model functionality
    sc_core::sc_in_clk clk_in;
    sc_core::sc_in<bool> rst_in;
    rapidq_simple_initiator_socket<clocked_source> socket;
};
