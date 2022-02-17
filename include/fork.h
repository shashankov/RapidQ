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
#include <deque>
// using namespace std;

template <unsigned bus_width = 512, unsigned num_sockets = 2>
class fork: public faas_module {
private:
    std::array<unsigned long, num_sockets> total_packets_sent = {0};

    virtual int get_socket() {
        while(true) {
            for (unsigned i = 0; i < num_sockets; i++) {
                if (blocked_sockets[i].read() == false) {
                    return i;
                }
            }

            sc_event_or_list unblock_events;
            for (unsigned i = 0; i < num_sockets; i++) {
                unblock_events |= blocked_sockets[i].negedge_event();
            }
            wait(unblock_events);
        }
    }

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
        MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
            << " delay = " << delay << std::endl;

        wait(delay);
        delay = SC_ZERO_TIME;

        // Simple pass through without content modification
        int socket = get_socket();
        {
            MODEL_REPORT(SC_FULL) << "Sending transaction to target id " << 
                std::hex << socket << std::endl;
        }
        initiators[socket]->b_transport(trans, delay);  // Blocking transport call
        total_packets_sent[socket]++;

        // Not checking for response validity here
        // Responsibilty is delegated to the initiator
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }

public:
    SC_HAS_PROCESS(fork);

    fork(sc_core::sc_module_name name)
    : faas_module(name)
    , target("target") {
        for (unsigned i = 0; i < num_sockets; i++) {
            initiators.emplace_back(("initiator" + std::to_string(i)).c_str());
        }

        MODEL_REPORT(SC_HIGH) << "Constructing fork module" << std::endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_FORK, this);
        
        target.register_b_transport(this, &fork::packet_received);
    }

    tlm_utils::simple_target_socket<fork, bus_width> target;
    std::deque<tlm_utils::simple_initiator_socket<fork, bus_width>> initiators;
    std::array<sc_core::sc_in<bool>, num_sockets> blocked_sockets;
};
