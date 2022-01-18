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
#include <list>
using namespace std;

template <unsigned bus_width = 512>
class fifo: public faas_module {
private:
    property<long> fifo_capacity;
    // unsigned long  = 0;
    sc_event not_empty, not_full;

    list<tlm::tlm_generic_payload*> pkt_fifo;

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
        MODEL_REPORT(SC_DEBUG) << "trans = { data = " << hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
            << " } delay = " << delay << " capacity = " << pkt_fifo.size() << endl;

        // FIFO needs synchronization to reorder packets
        // Using blocking transactions a wait becomes necessary
        wait(delay);
        delay = SC_ZERO_TIME;

        // If FIFO is full, wait until it is not full
        if (pkt_fifo.size() == fifo_capacity) {
            wait(not_full);
        }

        // Copy the transaction to the FIFO
        tlm::tlm_generic_payload* trans_copy = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        trans_copy->set_data_ptr(data_copy);
        trans_copy->deep_copy_from(trans);

        // Push transaction pointer into the FIFO (remember to delete it)
        pkt_fifo.push_back(trans_copy);

        // If the FIFO was empty before the arrival of this packet
        if (pkt_fifo.size() == 1) {
            // Notify that the FIFO is not empty anymore
            not_empty.notify();
        } else if (pkt_fifo.size() == fifo_capacity) {
            // Notify that the FIFO is full
            full.write(1);
        }

        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }

    void send_process() {
        while (true) {
            // Wait for FIFO to be not empty
            wait();

            // Send all packets still in the FIFO
            while(!pkt_fifo.empty()) {
                MODEL_REPORT(SC_DEBUG) << "trans = { data = " << hex <<
                    *(reinterpret_cast<unsigned *>(pkt_fifo.front()->get_data_ptr()))
                    << " }" << " capacity = " << pkt_fifo.size() << endl;

                sc_time delay = SC_ZERO_TIME;
                initiator->b_transport(*(pkt_fifo.front()), delay);  // Blocking transport call

                // Synchronize for packet pop from FIFO necessary for
                // correct calculation of occupancy of FIFO
                wait(delay);

                // Delete the transaction pointer
                delete pkt_fifo.front()->get_data_ptr();
                delete pkt_fifo.front();
                pkt_fifo.pop_front();

                // Notify that the FIFO is not full anymore
                not_full.notify();
            }
        }
    }

public:
    SC_HAS_PROCESS(fifo);

    fifo(sc_core::sc_module_name name, long fifo_capacity = -1)
    : faas_module(name)
    , fifo_capacity("fifo_capacity", fifo_capacity)
    , target("target")
    , initiator("initiator") {
        MODEL_REPORT(SC_MEDIUM) << "Constructing ideal fifo module" << endl;
        module_map[(const char*)(name)] = std::make_pair(FAAS_FIFO, this);

        target.register_b_transport(this, &fifo::packet_received);

        SC_THREAD(send_process);
        sensitive << not_empty;
    }

    sc_core::sc_out<bool> full;
    tlm_utils::simple_target_socket<fifo, bus_width> target;
    tlm_utils::simple_initiator_socket<fifo, bus_width> initiator;
};
