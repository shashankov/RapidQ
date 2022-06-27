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
#include <list>
#include <random>
#include "faas_distribution.h"

class source_mm: public faas_module {
private:
    friend class trace;

    property<double> throughput;
    property<unsigned long> max_count;
    property<unsigned int> avg_window;

    std::default_random_engine generator;
    faas_distribution_base *distribution;

    recorder throughput_recorder;
    recorder latency_recorder;
    std::list<sc_core::sc_time> delay_log;

    unsigned long total_packets_sent = 0;
    unsigned long total_packets_dropped = 0;
    sc_core::sc_time current_time = SC_ZERO_TIME;

    void update_packets_sent(sc_time curr_time, sc_time delay);
    void create_distribution();
    int set_property(std::string name, std::string value);

    virtual void start_of_simulation();
    virtual void end_of_simulation();

    void thread_process();

public:
    SC_HAS_PROCESS(source_mm);

    source_mm(sc_core::sc_module_name name, double throughput = 1,
        unsigned long max_count = -1, unsigned int avg_window = 10);
    ~source_mm();

    tlm_utils::simple_initiator_socket<source_mm> socket;
};
