#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <random>
#include <unordered_map>
// using namespace std;

class sink: public rapidq_module {
private:
    unsigned total_packets_received = 0;
    sc_core::sc_time next_free_time = SC_ZERO_TIME;

    std::unordered_map<unsigned, recorder*> latency_recorders;
    recorder total_latency_recorder;
    recorder utilization_recorder, throughput_recorder;

    int set_property(std::string name, std::string value);

    inline virtual void start_of_simulation() { set_module_done(true); }
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);

public:
    SC_HAS_PROCESS(sink);

    sink(sc_module_name name, std::string throughput = "2");
    ~sink();

    rapidq_simple_target_socket<sink> socket;
};
