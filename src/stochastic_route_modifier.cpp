#include "stochastic_route_modifier.h"

void stochastic_route_modifier::create_distribution() {
    std::list<float> &probabilities_list = probabilities;
    if (probabilities_list.size() != routes.size()) {
        SC_REPORT_ERROR("stochastic_route_modifier", "probabilities must have the same size as the number of routes");
    }

    std::string msg;
    msg += "Setting up distribution with probabilities = {";
    for (auto p : probabilities_list) {
        msg += std::to_string(p) + " ";
    }
    MODEL_REPORT(SC_DEBUG) << msg << "}" << std::endl;

    float prob_sum = std::accumulate(probabilities_list.begin(), probabilities_list.end(), 0.0);
    if ((prob_sum > 1.0 ? (prob_sum - 1.0) : (1.0 - prob_sum)) > 1E-5) {
        char msg[256];
        sprintf(msg, "probabilities must sum to 1.0, but sum is %f", prob_sum);
        SC_REPORT_ERROR("stochastic_route_modifier", msg);
    }

    if (distribution != nullptr) {
        delete distribution;
    }
    distribution = new std::discrete_distribution<unsigned>(probabilities_list.begin(), probabilities_list.end());
}

void stochastic_route_modifier::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // Add routing information
    routing_extension *ext;
    trans.get_extension(ext);
    if (ext == 0) {
        ext = new routing_extension();
        trans.set_auto_extension(ext);
    }
    ext->routes[module_id] = routes[(*distribution)(generator)];
    initiator->b_transport(trans, delay);  // Blocking transport call

    total_packets_sent++;
}

void stochastic_route_modifier::start_of_simulation() {
    set_module_done(true);

    module_id = rapidq_module::module_name_map[module_name];

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

stochastic_route_modifier::stochastic_route_modifier(sc_core::sc_module_name name, std::string module_name, std::vector<unsigned> routes, std::list<float> probabilities)
    : rapidq_module(name)
    , module_name(module_name)
    , routes(routes)
    , probabilities(probabilities)
    , target("target", this)
    , initiator("initiator", this) {

    if (probabilities.empty()) {
        this->probabilities = std::list<float>(routes.size(), 1.0 / routes.size());
    }

    MODEL_REPORT(SC_MEDIUM) << "Constructing stochastic route modifier module" << std::endl;
    set_module_type(type::RAPIDQ_STOCHASTIC_ROUTE_MODIFIER);

    target.register_b_transport(this, &stochastic_route_modifier::packet_received);

    create_distribution();
}

stochastic_route_modifier::~stochastic_route_modifier() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing stochastic route modifier module" << std::endl;
    if (distribution != nullptr) {
        delete distribution;
    }
}
