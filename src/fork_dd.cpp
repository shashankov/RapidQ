#include "fork_dd.h"
#include <algorithm>

unsigned fork_dd::get_socket() {
    return (*distribution)(generator);
}

void fork_dd::create_distribution() {
    std::list<float> &probabilities_list = probabilities;
    if (probabilities_list.size() != initiators.size()) {
        SC_REPORT_ERROR("fork_dd", "probabilities must have the same size as the number of sockets");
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
        SC_REPORT_ERROR("fork_dd", msg);
    }

    if (distribution != nullptr) {
        delete distribution;
    }
    distribution = new std::discrete_distribution<unsigned>(probabilities_list.begin(), probabilities_list.end());
}

int fork_dd::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "probabilities") == 0) {
        probabilities.set(trace::read_float_csv_util(value));
        create_distribution();
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

void fork_dd::start_of_simulation() {
    set_module_done(true);

    create_distribution();

    if (rapidq::is_graph_on() && n) {
        for (auto &module: initiators.get_target_modules()) {
            module->make_edge(n);
        }
    }
}

fork_dd::fork_dd(sc_core::sc_module_name name, unsigned num_sockets, std::list<float> probabilities)
: fork(name, num_sockets),
  probabilities("probabilities", probabilities, file_prefix) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing discrete distribution fork module" << std::endl;
    set_module_type(type::RAPIDQ_FORK_DD);

    this->target.register_b_transport(this, &fork_dd::packet_received);
}

fork_dd::~fork_dd() {
    if (distribution != nullptr) {
        delete distribution;
    }
}
