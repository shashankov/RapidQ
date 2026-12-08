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


// This is a abstract class for source modules which playback a trace file
class source_trace: public rapidq_module {
protected:
    friend class trace;

    property<unsigned int> avg_window;

    recorder inst_throughput_recorder, latency_recorder, throughput_recorder, drop_rate_recorder;
    std::list<sc_core::sc_time> delay_log;

    std::ifstream trace_file;
    std::vector<std::string> trace_fields;
    bool is_open_system;

    unsigned long total_packets_sent = 0;
    unsigned long total_packets_dropped = 0;
    sc_core::sc_time current_time = SC_ZERO_TIME;

    void update_packets_sent(sc_time curr_time, sc_time delay);
    int set_property(std::string name, std::string value);

    void start_of_simulation();

    void thread_process();

    bool parse_line(std::unordered_map<unsigned, double> &module_params);

    virtual void process_packet(
        std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) = 0;

public:
    SC_HAS_PROCESS(source_trace);

    source_trace(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10);
    ~source_trace();

    rapidq_simple_initiator_socket<source_trace> socket;
};
