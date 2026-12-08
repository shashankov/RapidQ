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

class closed_sys_source: public rapidq_module {
private:
    friend class trace;

    sc_event not_empty;

    property<unsigned> mpl;
    property<unsigned long> max_count;
    property<unsigned int> avg_window;

    sc_time latency_sum = SC_ZERO_TIME;

    recorder inst_throughput_recorder, latency_recorder;
    recorder send_throughput_recorder, recv_throughput_recorder;
    std::list<sc_core::sc_time> delay_log;

    unsigned long total_packets_sent = 0, total_packets_received = 0;
    unsigned active_packets = 0;
    sc_core::sc_time current_time = SC_ZERO_TIME;

    void update_packets_sent(sc_time curr_time, sc_time delay);
    int set_property(std::string name, std::string value);

    void start_of_simulation();
    virtual void end_of_simulation();

    void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void thread_process();

public:
    SC_HAS_PROCESS(closed_sys_source);

    closed_sys_source(sc_core::sc_module_name name, unsigned mpl = 1,
        unsigned long max_count = -1, unsigned int avg_window = 10);
    ~closed_sys_source();

    rapidq_simple_initiator_socket<closed_sys_source> initiator;
    rapidq_simple_target_socket<closed_sys_source> target;
};
