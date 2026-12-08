#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/peq_with_get.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <random>
#include <map>

class parallel_server: public rapidq_module {
private:
    property<unsigned> parallelism;

    sc_event transaction_ready, transaction_done;

    unsigned total_packets_received = 0;

    tlm_utils::peq_with_get<tlm::tlm_generic_payload> ongoing_transactions;
    unsigned ongoing_transactions_count = 0;
    // tlm::tlm_generic_payload* current_transaction = nullptr;

    void create_distribution();
    int set_property(std::string name, std::string value);

    void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(parallel_server);

    parallel_server(sc_module_name name, std::string throughput = "2", unsigned parallelism = 2);
    ~parallel_server();

    rapidq_simple_target_socket<parallel_server> target;
    rapidq_simple_initiator_socket<parallel_server> initiator;
};
