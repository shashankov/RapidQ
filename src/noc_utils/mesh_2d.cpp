#include "noc_utils/mesh_2d.h"

void mesh_2d::end_of_elaboration() {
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

            for (unsigned i = 0; i < initiators.size(); i++) {
                routers[i].initiators[0].override_target_module(initiators[i].get_target_module());
            }
        }
    }
}

void mesh_2d::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) {
        if (depth == rapidq::get_graph_depth()) {
            for (auto &initiator: initiators) {
                initiator.get_target_module()->make_edge(n);
            }
        }
    }
}

mesh_2d::mesh_2d(sc_core::sc_module_name name, unsigned num_rows, unsigned num_cols,
    unsigned buffer_capacity, double delay)
: rapidq_module(name)
, targets("target", num_rows * num_cols)
, initiators("initiator", num_rows * num_cols)
, buffer_full("buffer_full", num_rows * num_cols)
, buffer_full_signals("buffer_full_signals", num_rows * num_cols * 5) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing 2D mesh NoC module" << std::endl;
    set_module_type(type::RAPIDQ_MESH_2D);

    depth = std::count(this->name(), this->name() + strlen(this->name()), '.');

    unsigned num_routers = num_rows * num_cols;

    // Generate routers
    for (unsigned i = 0; i < num_rows; i++) {
        for (unsigned j = 0; j < num_cols; j++) {
            unsigned router_id = i * num_cols + j;
            routers.emplace_back(("router_" + std::to_string(router_id)).c_str(),
                this->module_id, num_rows, num_cols, i, j, buffer_capacity, delay);

            routers[i * num_cols + j].initiators[0].bind(initiators[i * num_cols + j]);
            targets[i * num_cols + j].bind(routers[i * num_cols + j].targets[0]);
            routers[i * num_cols + j].buffer_full[0].bind(buffer_full[i * num_cols + j]);
        }
    }

    for (unsigned i = 0; i < num_rows; i++) {
        for (unsigned j = 0; j < num_cols; j++) {
            if (i != 0) {
                // Initiator needs to bind to target in that order due to limitation in the graphing tool
                routers[i * num_cols + j].north_out->bind(*(routers[(i - 1) * num_cols + j].south_in));
                routers[(i - 1) * num_cols + j].south_out->bind(*(routers[i * num_cols + j].north_in));
                routers[i * num_cols + j].north_buffer->bind(buffer_full_signals[(i * num_cols + j) * 5 + 0]);
                routers[(i - 1) * num_cols + j].south_buffer->bind(buffer_full_signals[((i - 1) * num_cols + j) * 5 + 1]);
            }

            if (j != 0) {
                routers[i * num_cols + j].west_out->bind(*(routers[i * num_cols + j - 1].east_in));
                routers[i * num_cols + j - 1].east_out->bind(*(routers[i * num_cols + j].west_in));
                routers[i * num_cols + j].west_buffer->bind(buffer_full_signals[(i * num_cols + j) * 5 + 2]);
                routers[i * num_cols + j - 1].east_buffer->bind(buffer_full_signals[(i * num_cols + j - 1) * 5 + 3]);
            }
        }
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

mesh_2d::~mesh_2d() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing 2D Mesh NoC module" << std::endl;
}
