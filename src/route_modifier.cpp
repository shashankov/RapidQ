#include "route_modifier.h"

void route_modifier::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // Add routing information
    routing_extension *ext;
    trans.get_extension(ext);
    if (ext == 0) {
        ext = new routing_extension();
        trans.set_auto_extension(ext);
    }

    for (auto route : processed_routes) {
        ext->routes[route.first] = route.second;
    }
    initiator->b_transport(trans, delay);  // Blocking transport call

    total_packets_sent++;
}

void route_modifier::start_of_simulation() {
    set_module_done(true);

    for (auto& route : (*routes)) {
        processed_routes[faas_module::module_name_map[route.first]] = route.second;
    }
    delete routes;

    if (faas::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

route_modifier::route_modifier(sc_core::sc_module_name name, std::vector<std::pair<std::string, unsigned>> routes)
: faas_module(name)
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing route modifier module" << std::endl;
    module_map.emplace_back(type::FAAS_ROUTE_MODIFIER, this);

    target.register_b_transport(this, &route_modifier::packet_received);
    set_module_done(true);

    this->routes = new std::vector<std::pair<std::string, unsigned>>(routes);
}

route_modifier::~route_modifier() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing route modifier module" << std::endl;
}
