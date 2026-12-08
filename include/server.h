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

class server: public rapidq_module {
private:
    sc_event transaction_ready, transaction_done;

    unsigned total_packets_received = 0;
    recorder utilization_recorder, backpressure_recorder, throughput_recorder;

    tlm::tlm_generic_payload* current_transaction = nullptr;
    bool transaction_in_progress = false;

    std::unordered_map<unsigned, std::pair<unsigned, sc_core::sc_time>> latency_sum;

    int set_property(std::string name, std::string value);

    void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(server);

    server(sc_module_name name, std::string throughput = "2");
    ~server();

    rapidq_simple_target_socket<server> target;
    rapidq_simple_initiator_socket<server> initiator;

    sc_port<sc_signal_write_if<bool>, 1, SC_ZERO_OR_MORE_BOUND> busy;
};
