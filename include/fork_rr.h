#pragma once

#include "fork_base.h"

template <unsigned bus_width = 512, unsigned num_sockets = 2>
class fork_rr: public fork_base<bus_width, num_sockets> {
private:
    unsigned curr_id = 0;

    unsigned get_socket() {
        while(true) {
            unsigned i = curr_id;
            do {
                if (this->blocked_sockets[i].read() == false) {
                    curr_id = (i + 1) % num_sockets;
                    return i;
                }

                i = (i + 1) % num_sockets;
            } while (i != curr_id); // Loop until we find a socket that is not blocked

            sc_event_or_list unblock_events;
            for (unsigned i = 0; i < num_sockets; i++) {
                unblock_events |= this->blocked_sockets[i].negedge_event();
            }
            wait(unblock_events);
        }
    }

public:
    SC_HAS_PROCESS(fork_rr);

    fork_rr(sc_core::sc_module_name name)
    : fork_base<bus_width, num_sockets>(name) {
        MODEL_REPORT(SC_HIGH) << "Constructing fork round-robin module" << std::endl;
        faas_module::module_map[(const char*)(name)] = 
            std::make_pair(faas_module::type::FAAS_FORK_RR, this);
        
        this->target.register_b_transport(this, &fork_rr::packet_received);
    }

};
