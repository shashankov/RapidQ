#include "fork.h"

void fork::start_of_simulation() {
    if (faas::is_graph_on()) {
        Agedge_t *e;

        for (auto &module: initiators.get_target_modules()) {
            e = agedge(faas::g, n, module->get_node(), 0, 1);
        }
    }
}

void fork::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Check for routing extension else use defined logic
    routing_extension *ext;
    trans.get_extension(ext);
    int socket;
    if (ext) {
        auto it = ext->routes.find(this->module_id);
        if (it != ext->routes.end()) {
            socket = it->second;
        }
        else {
            socket = get_socket();
        }
    }
    else {
        socket = get_socket();
    }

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

fork::fork(sc_core::sc_module_name name, unsigned num_sockets)
: faas_module(name)
, target("target", this)
, initiators("initiators", this) {
    blocked_sockets = new sc_core::sc_in<bool>[num_sockets];
    total_packets_sent = new unsigned long[num_sockets];

    set_module_done(true);
}
