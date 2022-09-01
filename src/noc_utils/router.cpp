#include "noc_utils/router.h"

// void router::packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay) {
//     MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

//     routing_extension *ext;
//     trans.get_extension(ext);
//     if (ext == 0) {
//         SC_REPORT_ERROR("extension", "router could not find a routing extension");
//     } else if (ext->routes.find(this->module_id) == ext->routes.end()) {
//         SC_REPORT_ERROR("extension", ("router could not find a route for " + std::string(this->name())).c_str());
//     }
//     int output_id = ext->routes[this->module_id];

//     // Need to wait to allow for synchronization
//     wait(delay);
//     delay = SC_ZERO_TIME;

//     send_mutex[output_id].lock();
//     if (sc_time_stamp() < next_free_time[output_id]) {
//         delay = next_free_time[output_id] - sc_time_stamp();
//     }
//     initiators[output_id]->b_transport(trans, delay);  // Blocking transport call
//     next_free_time[output_id] = sc_time_stamp() + delay;

//     send_mutex[output_id].unlock();

//     trans.set_response_status(tlm::TLM_OK_RESPONSE);
// }

// void router::start_of_simulation() {
//     // Allocate now that the number of outputs are knowns
//     send_mutex = new sc_mutex[initiators.size()];
//     next_free_time = new sc_time[initiators.size()];
// }

router::router(sc_core::sc_module_name name, unsigned noc_id,
    std::vector<unsigned> table, unsigned num_inputs,
    unsigned num_outputs, unsigned buffer_capacity, double delay)
: faas_module(name)
, crossbar_switch("crossbar")
, targets("target", num_inputs)
, initiators("initiator", num_outputs)
, buffer_full("buffer_full", num_inputs) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing router module" << std::endl;
    module_map.emplace_back(type::FAAS_ROUTER, this);

    noc_id = (noc_id == (unsigned) -1) ? this->module_id : noc_id;

    for (unsigned i = 0; i < num_inputs; i++) {
        initiators[i].set_module(this);
        targets[i].set_module(this);

        input_buffers.emplace_back(("input_buffer_" + std::to_string(i)).c_str(), buffer_capacity);
        routing_tables.emplace_back(("routing_table_" + std::to_string(i)).c_str(), table, noc_id, crossbar_switch.get_id());
        delay_elements.emplace_back(("delay_element_" + std::to_string(i)).c_str(), std::to_string(delay));

        delay_elements[i].replace_distribution("constant", std::to_string(delay));

        input_buffers[i].full.bind(buffer_full[i]);
        targets[i].bind(input_buffers[i].target);
        input_buffers[i].initiator.bind(routing_tables[i].target);
        routing_tables[i].initiator.bind(crossbar_switch.targets);
        crossbar_switch.initiators.bind(delay_elements[i].target);
        delay_elements[i].initiator.bind(initiators[i]);
    }

    set_module_done(true);
}

router::~router() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing router module" << std::endl;
}
