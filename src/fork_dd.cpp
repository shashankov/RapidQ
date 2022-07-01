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
        std::list<float> probabilities_list;
        std::string delimiter = ",";

        size_t oldpos = 0, pos = 0;
        std::string token;
        do {
            pos = value.find(delimiter, oldpos);
            token = value.substr(oldpos, pos);
            oldpos = pos + 1;

            probabilities_list.push_back(std::stod(token));
        } while(pos != std::string::npos);

        probabilities.set(probabilities_list);
        create_distribution();
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

void fork_dd::start_of_simulation() {
    create_distribution();
}

fork_dd::fork_dd(sc_core::sc_module_name name, unsigned num_sockets, std::list<float> probabilities)
: fork(name, num_sockets),
  probabilities("probabilities", probabilities, file_prefix) {
    MODEL_REPORT(SC_HIGH) << "Constructing discrete distribution fork module" << std::endl;
    faas_module::module_map.emplace_back(type::FAAS_FORK_DD, this);

    generator.seed(time(NULL) + module_map.size());

    this->target.register_b_transport(this, &fork_dd::packet_received);
}
