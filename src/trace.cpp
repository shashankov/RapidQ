#include "trace.h"

#include <cstring>
#include <ctime>

using namespace sc_core;
using namespace std;

trace::cmd trace::parse_command(const char* token) {
    if ((token == NULL) || (strcmp(token, "#") == 0)) return cmd::COMMENT;
    if (isdigit(token[0])) return cmd::VAL;
    if (strcmp(token, "setmod") == 0) return cmd::SETMOD;
    if (strcmp(token, "setprop") == 0) return cmd::SETPROP;
    if (strcmp(token, "setval") == 0) return cmd::SETVAL;
    if (strcmp(token, "repeat") == 0) return cmd::REPEAT;
    if (strcmp(token, "end") == 0) return cmd::END;
    if (strcmp(token, "wmode") == 0) return cmd::WAITMODE;
    return cmd::ERROR;
}

trace::wait_mode trace::set_wait_mode(const char* token) {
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
            std::exponential_distribution<double> distribution(1/wait_time.to_seconds());
            wait(sc_time::from_seconds(distribution(generator)));
            break;
        }
        case wait_mode::ERROR:
            std::cerr << "Error: Invalid wait mode" << std::endl;
            break;
    }
}

void trace::trace_process() {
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
                mod_name = strtok_r(nullptr, " \t", &saveptr);
                mod_set = true;
                MODEL_REPORT(SC_FULL) << "Setting model name to: " << mod_name << endl;
                break;
            }
            case cmd::SETPROP: {
                prop_name = strtok_r(nullptr, " \t", &saveptr);
                prop_set = true;
                MODEL_REPORT(SC_FULL) << "Setting property name to: " << prop_name << endl;
                break;
            }
            case cmd::SETALL: 
                tmp_mod_name = strtok_r(nullptr, " \t", &saveptr);
                tmp_prop_name = strtok_r(nullptr, " \t", &saveptr);

                mod_known = true;
                prop_known = true;

            case cmd::SETVAL: 
                token = strtok_r(nullptr, " \t", &saveptr);

            case cmd::VAL: {
                if (!mod_known) {
                    MODEL_REPORT(SC_FULL) << "Model name not set" << endl;
                    break;
                }
                if (!prop_known) {
                    MODEL_REPORT(SC_FULL) << "Property name not set" << endl;
                    break;
                }

                sc_time offset = sc_time::from_string(token);
                
                // Wait for simulation to reach the set time
                wait_advanced(offset);

                token = strtok_r(nullptr, " \t", &saveptr);

                MODEL_REPORT(SC_FULL) << "Setting property: " << 
                    tmp_prop_name << " of module: " << tmp_mod_name << " to: " << 
                    token << endl; 
                faas_module::module_map[mod_name].second->set_property(prop_name, token);

                break;
            }
            case cmd::REPEAT:
                return_pos = file.tellg();
                return_line = line_number;

                token = strtok_r(nullptr, " \t", &saveptr);
                loop_count = atoi(token);
                
                break;
            case cmd::END:
                if (loop_count != 0) {
                    loop_count--;
                    file.seekg(return_pos);
                    return_line = line_number;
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
}

trace::trace(sc_core::sc_module_name name, const char *file_name)
: sc_core::sc_module(name),
  file(file_name) {
    SC_THREAD(trace_process);

    // Check if file is open
    if (!file.is_open()) {
        MODEL_REPORT(SC_ERROR) << "Could not open trace file: " << file_name << endl;
        exit(-1);
    }

    generator.seed(time(NULL));

}
