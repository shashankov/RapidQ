#include "faas_module.h"

tlm::tlm_extension_base* faas_extension::clone() const {
    faas_extension* ext = new faas_extension(this->transaction_id);
    ext->source_module = this->source_module;
    ext->birth_time = this->birth_time;
    ext->latency_recorder = this->latency_recorder;
    return ext;
}

void faas_extension::copy_from(tlm::tlm_extension_base const &ext) {
    faas_extension const &other = static_cast<faas_extension const &>(ext);

    this->source_module = other.source_module;
    this->birth_time = other.birth_time;
    this->latency_recorder = other.latency_recorder;
    this->transaction_id = other.transaction_id;
}

std::unordered_map<std::string, std::pair<faas_module::module_type, faas_module*>> faas_module::module_map;

faas_module::faas_module(sc_core::sc_module_name name, std::string file_prefix) 
    : sc_core::sc_module(name) {

    if (file_prefix != "") {
        this->file_prefix = file_prefix;
    } else {
        this->file_prefix = this->name();
    }
}

int faas_module::set_property(std::string name, std::string value) {
    SC_REPORT_WARNING("Not Implemented", "set_property() not implemented");

    return -1;
}
