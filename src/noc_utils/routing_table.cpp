#include "noc_utils/routing_table.h"

void routing_table::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans = { data = " << std::hex << *(reinterpret_cast<int*>(trans.get_data_ptr()))
        << " delay = " << delay << std::endl;

    // Add routing information
    routing_extension *ext;
    trans.get_extension(ext);
    if ((ext == 0) || (ext->routes.find(noc_id) == ext->routes.end())) {
        SC_REPORT_ERROR("extension", "missing routing extension or route for the NoC");
    }
    ext->routes[crossbar_id] = table[ext->routes[noc_id]];
    initiator->b_transport(trans, delay);  // Blocking transport call
}

void routing_table::start_of_simulation() {
    set_module_done(true);

    if (faas::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

routing_table::routing_table(sc_core::sc_module_name name, std::vector<unsigned> table, unsigned noc_id, unsigned crossbar_id)
: faas_module(name)
, table(table)
, crossbar_id(crossbar_id)
, noc_id(noc_id)
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing routing table module" << std::endl;
    module_map.emplace_back(type::FAAS_ROUTING_TABLE, this);

    target.register_b_transport(this, &routing_table::packet_received);
}

routing_table::~routing_table() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing routing table module" << std::endl;
}
