#include "noc_utils/double_ring.h"

void double_ring::end_of_elaboration() {
    if (rapidq::is_graph_on() && n) {
        if (depth == rapidq::get_graph_depth()) {
            for (auto &router: routers) {
                router.delete_node();
            }
        } else if (depth < rapidq::get_graph_depth()) {
            agdelnode(rapidq::g, n);
            sub_graph = agsubg(rapidq::g, (char *) ("cluster." + std::string(this->name())).c_str(), 1);

            for (auto &router: routers) {
                router.add_to_subgraph(sub_graph);
            }

            for (unsigned int i = 0; i < initiators.size(); i++) {
                routers[i].initiators[0].override_target_module(initiators[i].get_target_module());
            }
        }
    }
}

void double_ring::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) {
        if (depth == rapidq::get_graph_depth()) {
            for (auto &initiator: initiators) {
                initiator.get_target_module()->make_edge(n);
            }
        }
    }
}

double_ring::double_ring(sc_core::sc_module_name name, unsigned num_routers,
    unsigned buffer_capacity, double delay)
: rapidq_module(name)
, targets("target", num_routers)
, initiators("initiator", num_routers)
, buffer_full("buffer_full", num_routers)
, buffer_full_signals("buffer_full_signals", num_routers * 2) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing double ring NoC module" << std::endl;
    set_module_type(type::RAPIDQ_DOUBLE_RING);

    depth = std::count(this->name(), this->name() + strlen(this->name()), '.');

    for (unsigned i = 0; i < num_routers; i++) {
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

    if (depth == rapidq::get_graph_depth()) {
        for (auto &target: targets) {
            target.set_module(this);
        }
        for (auto &initiator: initiators) {
            initiator.set_module(this);
        }
    } else if (depth < rapidq::get_graph_depth()) {
        for (unsigned i = 0; i < num_routers; i++) {
            targets[i].set_module(&routers[i]);
            initiators[i].set_module(&routers[i]);
        }
    }
}


double_ring::~double_ring() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing double ring NoC module" << std::endl;
}
