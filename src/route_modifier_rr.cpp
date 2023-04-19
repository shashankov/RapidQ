#include "route_modifier_rr.h"

void route_modifier_rr::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // Add routing information
    routing_extension *ext;
    trans.get_extension(ext);
    if (ext == 0) {
        ext = new routing_extension();
        trans.set_auto_extension(ext);
    }
    ext->routes[module_id] = routes[current_route];
    current_route_count++;
    if (current_route_count == period) {
        current_route = (current_route + 1) % routes.size();
        current_route_count = 0;
    }

    initiator->b_transport(trans, delay);  // Blocking transport call

    total_packets_sent++;
}

void route_modifier_rr::start_of_simulation() {
    set_module_done(true);

    module_id = faas_module::module_name_map[module_name];

    if (faas::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

route_modifier_rr::route_modifier_rr(sc_core::sc_module_name name, std::string module_name, std::vector<unsigned> routes, unsigned period)
    : faas_module(name)
    , module_name(module_name)
    , routes(routes)
    , period(period)
    , target("target", this)
    , initiator("initiator", this) {

    MODEL_REPORT(SC_MEDIUM) << "Constructing stochastic route modifier module" << std::endl;
    module_map.emplace_back(type::FAAS_ROUTE_MODIFIER_RR, this);

    target.register_b_transport(this, &route_modifier_rr::packet_received);

    current_route = 0;
    current_route_count = 0;
}

route_modifier_rr::~route_modifier_rr() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing round-robin route modifier module" << std::endl;
}
