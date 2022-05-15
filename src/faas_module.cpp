#include "faas_module.h"

tlm::tlm_extension_base* faas_extension::clone() const {
    faas_extension* ext = new faas_extension(this->transaction_id);
    ext->source_id = this->source_id;
    ext->birth_time = this->birth_time;
    ext->latency_recorder = this->latency_recorder;
    return ext;
}

void faas_extension::copy_from(tlm::tlm_extension_base const &ext) {
    faas_extension const &other = static_cast<faas_extension const &>(ext);

    this->source_id = other.source_id;
    this->birth_time = other.birth_time;
    this->latency_recorder = other.latency_recorder;
    this->transaction_id = other.transaction_id;
}

std::unordered_map<std::string, unsigned> faas_module::module_name_map;
std::vector<std::pair<faas_module::type, faas_module*>> faas_module::module_map;
std::vector<bool> faas_module::module_done_vec;
unsigned faas_module::module_count = 0;

faas_module::faas_module(sc_core::sc_module_name name, std::string file_prefix)
    : sc_core::sc_module(name) {

    if (file_prefix != "") {
        this->file_prefix = file_prefix;
    } else {
        this->file_prefix = this->name();
    }

    module_id = module_count++;
    module_done_vec.push_back(false);

    module_name_map[this->name()] = module_id;
}

void faas_module::set_module_done(bool done) {
    module_done_vec[module_id] = done;

    if (done) {
        for (auto const &module_done: module_done_vec) {
            if (!module_done) {
                return;
            }
        }

        sc_core::sc_stop();
    }
}

int faas_module::set_property(std::string name, std::string value) {
    SC_REPORT_WARNING("Not Implemented", "set_property() not implemented");

    return -1;
}
