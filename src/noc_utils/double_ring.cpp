#include "noc_utils/double_ring.h"

double_ring::double_ring(sc_core::sc_module_name name, unsigned num_routers,
    unsigned buffer_capacity, double delay)
: faas_module(name)
, targets("target", num_routers)
, initiators("initiator", num_routers)
, buffer_full("buffer_full", num_routers)
, buffer_full_signals("buffer_full_signals", num_routers * 2) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing double ring NoC module" << std::endl;
    module_map.emplace_back(type::FAAS_DOUBLE_RING, this);

    for (unsigned i = 0; i < num_routers; i++) {
        initiators[i].set_module(this);
        targets[i].set_module(this);

        std::vector<unsigned> table(num_routers);
        for (unsigned j = 0; j < num_routers; j++) {
            unsigned forward = (j + num_routers - i) % num_routers;
            table[j] = ((forward == 0) ? 0 : (forward <= num_routers/2 ? 1 : 2));
        }
        routers.emplace_back(("router_" + std::to_string(i)).c_str(),
            this->module_id, table, 3, 3, buffer_capacity, delay);

        routers[i].initiators[0].bind(initiators[i]);
        targets[i].bind(routers[i].targets[0]);
        routers[i].buffer_full[0].bind(buffer_full[i]);
        routers[i].buffer_full[1].bind(buffer_full_signals[i * 2]);
        routers[i].buffer_full[2].bind(buffer_full_signals[i * 2 + 1]);
    }

    for (unsigned i = 0; i < num_routers; i++) {
        routers[i].initiators[1].bind(routers[(i + 1) % num_routers].targets[2]);
        routers[i].initiators[2].bind(routers[(i + num_routers - 1) % num_routers].targets[1]);
    }

    set_module_done(true);
}

double_ring::~double_ring() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing double ring NoC module" << std::endl;
}
