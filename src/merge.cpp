#include "merge.h"

void merge::packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    // Need to wait to allow for synchronization
    wait(delay);
    delay = SC_ZERO_TIME;

    send_mutex.lock();
    // Simple pass through without content modification
    // sc_time start_time = delay + sc_time_stamp();
    if(sc_time_stamp() < next_free_time) {
        delay = next_free_time - sc_time_stamp();
    }
    initiator->b_transport(trans, delay);  // Blocking transport call
    next_free_time = sc_time_stamp() + delay;

    send_mutex.unlock();

    // Not checking for response validity here
    // Responsibilty is delegated to the initiator
    total_packets_received[socket_id]++;

    trans.set_response_status(tlm::TLM_OK_RESPONSE);

}

void merge::start_of_simulation() {
    total_packets_received = new unsigned long[targets.size()];

    if (faas::is_graph_on()) Agedge_t *e = agedge(faas::g, n, initiator.get_target_module()->get_node(), 0, 1);
}

merge::merge(sc_core::sc_module_name name)
: faas_module(name)
, initiator("initiator", this)
, targets("targets", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing merge module" << std::endl;
    module_map.emplace_back(type::FAAS_MERGE, this);

    targets.register_b_transport(this, &merge::packet_received);
    set_module_done(true);
}

merge::~merge() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing merge module" << std::endl;
}
