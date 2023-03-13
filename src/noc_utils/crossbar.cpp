#include "noc_utils/crossbar.h"

void crossbar::packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    routing_extension *ext;
    trans.get_extension(ext);
    if (ext == 0) {
        SC_REPORT_ERROR("extension", "crossbar could not find a routing extension");
    } else if (ext->routes.find(this->module_id) == ext->routes.end()) {
        SC_REPORT_ERROR("extension", ("crossbar could not find a route for " + std::string(this->name())).c_str());
    }
    int output_id = ext->routes[this->module_id];

    // Need to wait to allow for synchronization
    wait(delay);
    delay = SC_ZERO_TIME;

    send_mutex[output_id].lock();
    if (sc_time_stamp() < next_free_time[output_id]) {
        delay = next_free_time[output_id] - sc_time_stamp();
    }
    initiators[output_id]->b_transport(trans, delay);  // Blocking transport call
    next_free_time[output_id] = sc_time_stamp() + delay;

    send_mutex[output_id].unlock();

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void crossbar::start_of_simulation() {
    set_module_done(true);

    // Allocate now that the number of outputs are knowns
    send_mutex = new sc_mutex[initiators.size()];
    next_free_time = new sc_time[initiators.size()];

    if (faas::is_graph_on() && n) {
        for (auto &module: initiators.get_target_modules()) {
            module->make_edge(n);
        }
    }
}

crossbar::crossbar(sc_core::sc_module_name name)
: faas_module(name)
, targets("targets", this)
, initiators("initiators", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing crossbar module" << std::endl;
    module_map.emplace_back(type::FAAS_CROSSBAR, this);

    targets.register_b_transport(this, &crossbar::packet_received);
}

crossbar::~crossbar() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing crossbar module" << std::endl;
}
