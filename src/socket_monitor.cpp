#include "socket_monitor.h"

std::string socket_monitor::recorder_msg(sc_time start_time, tlm::tlm_generic_payload& trans) {
    char msg[256];
    sprintf(msg, "%E", start_time.to_seconds());

    return msg;
}

void socket_monitor::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // Simple pass through without content modification
    sc_time start_time = delay + sc_time_stamp();
    initiator->b_transport(trans, delay);  // Blocking transport call

    // Not checking for response validity here
    // Responsibilty is delegated to the initiator

    total_packets_sent++;

    transport_recorder.record_event(sc_time_stamp() + delay, recorder_msg(start_time, trans));
}

void socket_monitor::start_of_simulation() {
    if (faas::is_graph_on()) Agedge_t *e = agedge(faas::g, n, initiator.get_target_module()->get_node(), 0, 1);
}

void socket_monitor::end_of_simulation() {
    transport_recorder.close_file();
}

socket_monitor::socket_monitor(sc_core::sc_module_name name)
: faas_module(name)
, transport_recorder(file_prefix, "transport", SC_FULL)
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing socket monitor module" << std::endl;
    module_map.emplace_back(type::FAAS_MONITOR, this);

    target.register_b_transport(this, &socket_monitor::packet_received);
    set_module_done(true);
}

socket_monitor::~socket_monitor() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing socket monitor module" << std::endl;
}
