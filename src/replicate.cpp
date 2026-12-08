#include "replicate.h"

void replicate::start_of_simulation() {
    if (rapidq::is_graph_on() && n) {
        for (auto &module: initiators.get_target_modules()) {
            module->make_edge(n);
        }
    }

    set_module_done(true);
}

void replicate::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    set_module_done(false);

    sc_event_and_list unblock_events;
    bool all_unblocked = true;
    for (unsigned i = 0; i < initiators.size(); i++) {
        if (this->blocked_sockets[i].read() == true) {
            unblock_events &= this->blocked_sockets[i].negedge_event();
            all_unblocked = false;
        }
    }
    if (!all_unblocked)
        wait(unblock_events);

    for (unsigned socket = 0; socket < initiators.size(); socket++) {
        // Create a new transaction for each initiator
        tlm::tlm_generic_payload* new_trans;
        rapidq_extension* ext;

        new_trans = rapidq_module::mm.malloc();
        new_trans->get_extension(ext);
        unsigned char *data = new unsigned char[trans.get_data_length()];
        new_trans->set_data_ptr(data);
        new_trans->deep_copy_from(trans);

        sc_time out_delay = SC_ZERO_TIME;
        initiators[socket]->b_transport(*new_trans, out_delay);  // Blocking transport call
        total_packets_sent[socket]++;

        new_trans->release();
    }

    set_module_done(true);

    // Not checking for response validity here
    // Responsibilty is delegated to the initiator
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

replicate::replicate(sc_core::sc_module_name name, unsigned num_sockets)
: rapidq_module(name)
, target("target", this)
, initiators("initiators", this) {
    blocked_sockets = new sc_core::sc_in<bool>[num_sockets];
    total_packets_sent = new unsigned long[num_sockets]();

    MODEL_REPORT(SC_MEDIUM) << "Constructing replicate module" << std::endl;
    set_module_type(type::RAPIDQ_REPLICATE);

    this->target.register_b_transport(this, &replicate::packet_received);
}

replicate::~replicate() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing replicate module" << std::endl;
    delete[] blocked_sockets;
    delete[] total_packets_sent;
}
