#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <queue>
// using namespace std;

class fifo_flit: public rapidq_module {
private:
    property<unsigned long> fifo_capacity;
    recorder occupancy_recorder, max_occupancy_recorder, latency_recorder;

    sc_core::sc_time next_free_time = SC_ZERO_TIME;
    sc_core::sc_time next_send_time = SC_ZERO_TIME;
    sc_event not_empty, not_full, update_occupancy_event;

    uint64_t incoming_packet_size = 0, outgoing_packet_size = 0;
    sc_core::sc_time last_updated_time = SC_ZERO_TIME;
    sc_core::sc_time prev_area_time = SC_ZERO_TIME;

    uint64_t occupancy = 0;
    uint64_t almost_full_threshold;
    std::queue<tlm::tlm_generic_payload*> pkt_fifo;
    std::queue<sc_time> pkt_time_fifo;
    sc_mutex queue_mutex;

    void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void update_occupancy();
    void update_occupancy_thread();

    double occupancy_area = 0;

    void send_process();

    void start_of_simulation();
    void end_of_simulation();

public:
    SC_HAS_PROCESS(fifo_flit);

    fifo_flit(sc_core::sc_module_name name, uint64_t fifo_capacity = -1, uint64_t almost_full_offset = 0);
    ~fifo_flit();

    template <typename T>
    int add_stat(std::string name, recorder::stat_type type, recorder::modifier_type mod = recorder::modifier_type::NONE, std::initializer_list<T> params = {}) {
        if (name == "occupancy") {
            occupancy_recorder.add_stat<double, T>(type, mod, params);
        } else if (name == "max_occupancy") {
            max_occupancy_recorder.add_stat<uint64_t, T>(type, mod, params);
        } else if (name == "latency") {
            latency_recorder.add_stat<sc_time, T>(type, mod, params);
        } else {
            SC_REPORT_ERROR("Recorder not found", "Recorder not found");
            return -1;
        }
        return 0;
    }

    sc_core::sc_out<bool> full;
    rapidq_simple_target_socket<fifo_flit> target;
    rapidq_simple_initiator_socket<fifo_flit> initiator;
};
