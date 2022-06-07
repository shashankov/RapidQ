#include "fork_overflow.h"

unsigned fork_overflow::get_socket() {
    while(true) {
        for (unsigned i = 0; i < initiators.size(); i++) {
            if (this->blocked_sockets[i].read() == false) {
                return i;
            }
        }

        sc_event_or_list unblock_events;
        for (unsigned i = 0; i < initiators.size(); i++) {
            unblock_events |= this->blocked_sockets[i].negedge_event();
        }
        wait(unblock_events);
    }
}

fork_overflow::fork_overflow(sc_core::sc_module_name name, unsigned num_sockets)
: fork(name, num_sockets) {
    MODEL_REPORT(SC_HIGH) << "Constructing fork overflow module" << std::endl;
    faas_module::module_map.emplace_back(faas_module::type::FAAS_FORK_OVERFLOW, this);

    this->target.register_b_transport(this, &fork_overflow::packet_received);
}
