#pragma once

#include "fork_base.h"

template <unsigned bus_width = 512, unsigned num_sockets = 2>
class fork_overflow: public fork_base<bus_width, num_sockets> {
private:
    unsigned get_socket() {
        while(true) {
            for (unsigned i = 0; i < num_sockets; i++) {
                if (this->blocked_sockets[i].read() == false) {
                    return i;
                }
            }

            sc_event_or_list unblock_events;
            for (unsigned i = 0; i < num_sockets; i++) {
                unblock_events |= this->blocked_sockets[i].negedge_event();
            }
            wait(unblock_events);
        }
    }

public:
    SC_HAS_PROCESS(fork_overflow);

    fork_overflow(sc_core::sc_module_name name)
    : fork_base<bus_width, num_sockets>(name) {
        MODEL_REPORT(SC_HIGH) << "Constructing fork overflow module" << std::endl;
        faas_module::module_map[(const char*)(name)] = 
            std::make_pair(faas_module::type::FAAS_FORK_OVERFLOW, this);
        
        this->target.register_b_transport(this, &fork_overflow::packet_received);
    }

};
