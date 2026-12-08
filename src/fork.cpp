#include "fork.h"

void fork::start_of_simulation() {
    if (rapidq::is_graph_on() && n) {
        for (auto &module: initiators.get_target_modules()) {
            module->make_edge(n);
        }
    }

    set_module_done(true);
}

void fork::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Check for extension else use defined logic
    routing_extension *ext;
    trace_extension *trace_ext;
    trans.get_extension(ext);
    trans.get_extension(trace_ext);

    int socket;
    if (trace_ext && trace_ext->params.find(this->module_id) != trace_ext->params.end()) {
        socket = lround(trace_ext->params[this->module_id]);
    } else if (ext && ext->routes.find(this->module_id) != ext->routes.end()) {
        socket = ext->routes[this->module_id];
    } else {
        socket = get_socket();
    }

    {
        MODEL_REPORT(SC_FULL) << "Sending transaction to target id " <<
            std::hex << socket << std::endl;
    }
    initiators[socket]->b_transport(trans, delay);  // Blocking transport call
    total_packets_sent[socket]++;
    counters[socket].record_event(sc_time_stamp(), 1);

    // Not checking for response validity here
    // Responsibilty is delegated to the initiator
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

fork::fork(sc_core::sc_module_name name, unsigned num_sockets)
: rapidq_module(name)
, target("target", this)
, initiators("initiators", this) {
    blocked_sockets = new sc_core::sc_in<bool>[num_sockets];
    total_packets_sent = new unsigned long[num_sockets];

    for (unsigned i = 0; i < num_sockets; i++) {
        counters.emplace_back(this->name(),
            ("fork_counter_" + std::to_string(i)).c_str(),
            SC_FULL, recorder::data_type::UINT);
        counters.back().add_stat<unsigned>(recorder::stat_type::COUNT);
    }
}
