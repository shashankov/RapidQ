#include "passthrough.h"

void passthrough::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {

    // Simple pass through without content modification
    initiator->b_transport(trans, delay);  // Blocking transport call

    // Not checking for response validity here
    // Responsibilty is delegated to the initiator

    total_packets_sent++;
}

void passthrough::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void passthrough::end_of_simulation() {
    // transport_recorder.close_file();
}

passthrough::passthrough(sc_core::sc_module_name name)
: rapidq_module(name)
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing passthrough module" << std::endl;
    set_module_type(type::RAPIDQ_MONITOR);

    target.register_b_transport(this, &passthrough::packet_received);
}

passthrough::~passthrough() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing passthrough module" << std::endl;
}
