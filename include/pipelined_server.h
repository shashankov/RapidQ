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

class pipelined_server: public rapidq_module {
private:
    sc_event transaction_ready, transaction_done;

    unsigned pipeline_latency;

    unsigned total_packets_received = 0;
    recorder utilization_recorder, backpressure_recorder, throughput_recorder;

    bool transaction_in_progress = false;

    tlm_utils::peq_with_get<tlm::tlm_generic_payload> ongoing_transactions;
    unsigned ongoing_transactions_count = 0;

    std::unordered_map<unsigned, std::pair<unsigned, sc_core::sc_time>> latency_sum;

    int set_property(std::string name, std::string value);

    void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(pipelined_server);

    pipelined_server(sc_module_name name, unsigned pipeline_latency, std::string throughput = "2");
    ~pipelined_server();

    rapidq_simple_target_socket<pipelined_server> target;
    rapidq_simple_initiator_socket<pipelined_server> initiator;

    sc_port<sc_signal_write_if<bool>, 1, SC_ZERO_OR_MORE_BOUND> busy;
};
