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

class fusion_server: public rapidq_module {
private:
    sc_mutex transaction_mutex;
    sc_event transaction_ready, transaction_done;
    std::vector<sc_event> transaction_ready_events, all_received_events;

    unsigned total_packets_received = 0;
    recorder utilization_recorder, backpressure_recorder, throughput_recorder;

    tlm::tlm_generic_payload* current_transaction = nullptr;
    bool transaction_in_progress = false;

    std::unordered_map<unsigned, std::pair<unsigned, sc_core::sc_time>> latency_sum;

    std::vector<unsigned> fuse_count;
    std::vector<unsigned> fuse_count_remaining;

    int set_property(std::string name, std::string value);

    void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(fusion_server);

    fusion_server(sc_module_name name, std::string throughput = "2", std::vector<unsigned> fuse_count = {});
    ~fusion_server();

    rapidq_multi_passthrough_target_socket<fusion_server> targets;
    rapidq_simple_initiator_socket<fusion_server> initiator;

    sc_port<sc_signal_write_if<bool>, 1, SC_ZERO_OR_MORE_BOUND> busy;
};
