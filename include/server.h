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
#include <unordered_map>
#include "faas_distribution.h"
// using namespace std;

class server: public faas_module {
private:
    property<double> throughput;

    sc_event transaction_ready, transaction_done;

    std::default_random_engine generator;
    faas_distribution_base *distribution;

    unsigned total_packets_received = 0;

    tlm::tlm_generic_payload* current_transaction = nullptr;
    bool transaction_in_progress = false;

    std::unordered_map<unsigned, std::pair<unsigned, sc_core::sc_time>> latency_sum;

    void create_distribution();
    int set_property(std::string name, std::string value);

    virtual void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(server);

    server(sc_module_name name, double throughput = 2);
    ~server();

    tlm_utils::simple_target_socket<server> target;
    tlm_utils::simple_initiator_socket<server> initiator;

    sc_port<sc_signal_inout_if<bool>, 1, SC_ZERO_OR_MORE_BOUND> busy;
};
