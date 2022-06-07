#include "fork_rr.h"

unsigned fork_rr::get_socket() {
    while(true) {
        unsigned i = curr_id;
        do {
            if (this->blocked_sockets[i].read() == false) {
                curr_id = (i + 1) % initiators.size();
                return i;
            }

            i = (i + 1) % initiators.size();
        } while (i != curr_id); // Loop until we find a socket that is not blocked

        sc_event_or_list unblock_events;
        for (unsigned i = 0; i < initiators.size(); i++) {
            unblock_events |= this->blocked_sockets[i].negedge_event();
        }
        wait(unblock_events);
    }
}

fork_rr::fork_rr(sc_core::sc_module_name name, unsigned num_sockets)
: fork(name, num_sockets) {
    MODEL_REPORT(SC_HIGH) << "Constructing fork round-robin module" << std::endl;
    faas_module::module_map.emplace_back(faas_module::type::FAAS_FORK_RR, this);

    this->target.register_b_transport(this, &fork_rr::packet_received);
}
