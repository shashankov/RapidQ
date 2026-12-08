#include "trace.h"

#include <cstring>
#include <ctime>

using namespace sc_core;
using namespace std;

std::vector<trace*> trace::traces;

trace::cmd trace::parse_command(const char* token) {
    if ((token == NULL) || (strncmp(token, "#", 1) == 0)) return cmd::COMMENT;
    if (isdigit(token[0])) return cmd::VAL;
    if (strcmp(token, "setmod") == 0) return cmd::SETMOD;
    if (strcmp(token, "setprop") == 0) return cmd::SETPROP;
    if (strcmp(token, "setall") == 0) return cmd::SETALL;
    if (strcmp(token, "setval") == 0) return cmd::SETVAL;
    if (strcmp(token, "repeat") == 0) return cmd::REPEAT;
    if (strcmp(token, "end") == 0) return cmd::END;
    if (strcmp(token, "wmode") == 0) return cmd::WAITMODE;
    return cmd::ERROR;
}

trace::wait_mode trace::set_wait_mode(const char* token) {
    if (token == NULL) return wait_mode::ERROR;
    if (strcmp(token, "det") == 0) return wait_mode::DET;
    if (strcmp(token, "exp") == 0) return wait_mode::STC_EXP;
    return wait_mode::ERROR;
}

void trace::wait_advanced(sc_core::sc_time wait_time) {
    switch(curr_wmode) {
        case wait_mode::DET:
            wait(wait_time);
            break;
        case wait_mode::STC_EXP: {
            double secs = wait_time.to_seconds();
            if (secs <= 0.0) {
                wait(sc_core::sc_get_time_resolution());
            } else {
                std::exponential_distribution<double> distribution(1.0 / secs);
                sc_time dt = sc_time::from_seconds(distribution(generator));
                if (dt <= SC_ZERO_TIME) {
                    dt = sc_core::sc_get_time_resolution();
                }
                wait(dt);
            }
            break;
        }
        case wait_mode::ERROR:
            std::cerr << "Error: Invalid wait mode" << std::endl;
            break;
    }
}

void trace::trace_process() {
    while (true) {
        char *token;

        streampos return_pos = file.tellg(), return_line = line_number;
        int loop_count = 0;

        while (!file.eof()) {
            file.getline(line, 256);
            line_number++;

            string tmp_mod_name = mod_name;
            string tmp_prop_name = prop_name;

            bool mod_known = mod_set, prop_known = prop_set;

            token = strtok_r(line, " \t", &saveptr);
            switch(parse_command(token)) {
                case cmd::COMMENT:
                    break;
                case cmd::WAITMODE:
                    token = strtok_r(NULL, " \t", &saveptr);
                    curr_wmode = set_wait_mode(token);
                    break;
                case cmd::SETMOD: {
                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing module name in setmod");
                        mod_set = false;
                        break;
                    }
                    mod_name = token;
                    MODEL_REPORT(SC_FULL) << "Setting model name to: " << mod_name << endl;
                    if (rapidq_module::module_name_map.find(mod_name) == rapidq_module::module_name_map.end()) {
                        SC_REPORT_ERROR("Trace", ("Module name: " + mod_name + " not found").c_str());
                        mod_set = false;
                    } else {
                        mod_set = true;
                    }
                    break;
                }

                case cmd::SETPROP: {
                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing property name in setprop");
                        prop_set = false;
                        break;
                    }
                    prop_name = token;
                    prop_set = true;
                    MODEL_REPORT(SC_FULL) << "Setting property name to: " << prop_name << endl;
                    break;
                }

                case cmd::SETALL:
                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing module name in setall");
                        break;
                    }
                    tmp_mod_name = token;
                    if (rapidq_module::module_name_map.find(tmp_mod_name) == rapidq_module::module_name_map.end()) {
                        SC_REPORT_ERROR("Trace", ("Module name: " + tmp_mod_name + " not found").c_str());
                        mod_known = false;
                    } else {
                        mod_known = true;
                    }
                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing property name in setall");
                        break;
                    }
                    tmp_prop_name = token;

                    prop_known = true;
                    /* fall through */

                case cmd::SETVAL: {
                    if (!mod_known) {
                        SC_REPORT_ERROR("Trace", "Module name not set");
                        break;
                    }
                    if (!prop_known) {
                        SC_REPORT_ERROR("Trace", "Property name not set");
                        break;
                    }

                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing value in setval/setall");
                        break;
                    }

                    MODEL_REPORT(SC_HIGH) << "Setting property: " <<
                        tmp_prop_name << " of module: " << tmp_mod_name << " to: " <<
                        token << endl;
                    rapidq_module::module_map[rapidq_module::module_name_map[tmp_mod_name]].second->set_property(tmp_prop_name, token);

                    break;
                }

                case cmd::VAL: {
                    if (!mod_known) {
                        SC_REPORT_ERROR("Trace", "Module name not set");
                        break;
                    }
                    if (!prop_known) {
                        SC_REPORT_ERROR("Trace", "Property name not set");
                        break;
                    }

                    sc_time offset = sc_time::from_string(token);

                    // Wait for simulation to reach the set time
                    wait_advanced(offset);

                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing value after timestamp");
                        break;
                    }

                    MODEL_REPORT(SC_HIGH) << "Setting property: " <<
                        tmp_prop_name << " of module: " << tmp_mod_name << " to: " <<
                        token << endl;
                    rapidq_module::module_map[rapidq_module::module_name_map[tmp_mod_name]].second->set_property(tmp_prop_name, token);

                    break;
                }

                case cmd::REPEAT:
                    return_pos = file.tellg();
                    return_line = line_number;

                    token = strtok_r(nullptr, " \t", &saveptr);
                    if (token == nullptr) {
                        SC_REPORT_ERROR("Trace", "Missing loop count in repeat");
                        break;
                    }
                    loop_count = atoi(token);

                    break;
                case cmd::END:
                    if (loop_count != 0) {
                        loop_count--;
                        file.clear();
                        file.seekg(return_pos);
                        line_number = return_line;
                    }
                    break;
                case cmd::ERROR:
                    SC_REPORT_ERROR("Trace", ("Unknown trace command: " + string(token)).c_str());
                    break;
                default:
                    SC_REPORT_ERROR("Trace", ("Command not implemented: " + string(token)).c_str());
                    break;
            }
        }

        wait(); // Wait for reset
    }
}

trace::trace(sc_core::sc_module_name name, const char *file_name)
: sc_core::sc_module(name)
, file_name(file_name) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing trace module: " << file_name << std::endl;
    traces.push_back(this);

    open_file();

    SC_THREAD(trace_process);
    sensitive << reset_event;

    generator.seed(time(NULL));
}

std::list<double> trace::read_double_csv_util(const std::string& csv) {
    std::list<double> values;
    std::string delimiter = ",";

    size_t oldpos = 0, pos = 0;
    std::string token;
    do {
        pos = csv.find(delimiter, oldpos);
        token = (pos == std::string::npos) ? csv.substr(oldpos) : csv.substr(oldpos, pos - oldpos);
        oldpos = pos + 1;

        values.push_back(std::stod(token));
    } while(pos != std::string::npos);

    return values;
}

std::list<float> trace::read_float_csv_util(const std::string& csv) {
    std::list<float> values;
    std::string delimiter = ",";

    size_t oldpos = 0, pos = 0;
    std::string token;
    do {
        pos = csv.find(delimiter, oldpos);
        token = (pos == std::string::npos) ? csv.substr(oldpos) : csv.substr(oldpos, pos - oldpos);
        oldpos = pos + 1;

        values.push_back(std::stof(token));
    } while(pos != std::string::npos);

    return values;
}

void trace::open_file() {
    file.open(file_name, std::ios::in);

    // Check if file is open
    if (!file.is_open()) {
        MODEL_REPORT(SC_ERROR) << "Could not open trace file: " << file_name << endl;
        exit(-1);
    }
}

void trace::reset_traces() {
    for (auto trace : traces) {
        trace->file.close();
        trace->open_file();

        trace->reset_event.notify();
    }
}
