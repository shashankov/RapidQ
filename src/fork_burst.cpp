#include "fork_burst.h"
#include <algorithm>

unsigned fork_burst::get_socket() {
    while (burst_count == 0) {
        current_socket = (current_socket + 1) % initiators.size();
        burst_count = distributions[current_socket](generator);
    }

    burst_count--;
    return current_socket;
}

void fork_burst::create_distribution() {
    std::list<float> &probabilities_list = probabilities;
    if (probabilities_list.size() != initiators.size()) {
        SC_REPORT_ERROR("fork_burst", "probabilities must have the same size as the number of sockets");
    }

    std::string msg;
    msg += "Setting up distributions with probabilities = {";
    for (auto p : probabilities_list) {
        msg += std::to_string(p) + " ";
    }
    MODEL_REPORT(SC_DEBUG) << msg << "}" << std::endl;

    if (distributions != nullptr) {
        delete[] distributions;
    }
    distributions = new std::geometric_distribution<unsigned>[initiators.size()];
    int i = 0;
    for (auto p : probabilities_list) {
        distributions[i++] = std::geometric_distribution<unsigned>(p);
    }
}

int fork_burst::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "probabilities") == 0) {
        probabilities.set(trace::read_float_csv_util(value));
        create_distribution();
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

void fork_burst::start_of_simulation() {
    set_module_done(true);

    create_distribution();

    if (rapidq::is_graph_on() && n) {
        for (auto &module: initiators.get_target_modules()) {
            module->make_edge(n);
        }
    }
}

fork_burst::fork_burst(sc_core::sc_module_name name, unsigned num_sockets, std::list<float> probabilities)
: fork(name, num_sockets)
, probabilities("probabilities", probabilities, file_prefix)
, current_socket(num_sockets - 1) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing discrete distribution fork module" << std::endl;
    set_module_type(type::RAPIDQ_FORK_BURST);

    this->target.register_b_transport(this, &fork_burst::packet_received);
}

fork_burst::~fork_burst() {
    if (distributions != nullptr) {
        delete[] distributions;
    }
}
