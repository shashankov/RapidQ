#include "faas_module.h"

std::unordered_map<std::string, std::pair<faas_module::module_type, faas_module*>> faas_module::module_map;

faas_module::faas_module(sc_core::sc_module_name name) : sc_core::sc_module(name) {}