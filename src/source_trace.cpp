#include "source_trace.h"
#include <algorithm>

void source_trace::update_packets_sent(sc_time curr_time, sc_time delay) {
    total_packets_sent++;

    delay_log.push_back(delay);
    if (delay_log.size() >= avg_window) {
        delay_log.pop_front();

        std::stringstream ss;
        ss << ((double) avg_window /
            std::accumulate(delay_log.begin(), delay_log.end(), SC_ZERO_TIME).to_seconds());
        inst_throughput_recorder.record_event(curr_time, ss.str());

        // delay_log.clear();
    }

    current_time = curr_time;
}

void source_trace::start_of_simulation() {
    set_module_done(false);

    if (rapidq::is_graph_on() && n) socket.get_target_module()->make_edge(n);
}

int source_trace::set_property(std::string name, std::string value) {
    SC_REPORT_ERROR("Model", "Not implemented");

    return 0;
}

bool source_trace::parse_line(std::unordered_map<unsigned, double> &params) {
    std::string line;
    while (std::getline(trace_file, line)) {
        line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
        if (line.empty()) {
            continue;
        }
        std::stringstream ss(line);
        std::string field;
        std::unordered_map<std::string, double> packet_data;

        size_t i = 0;
        while (std::getline(ss, field, ',') && i < trace_fields.size()) {
            packet_data[trace_fields[i]] = std::stod(field);
            i++;
        }

        std::unordered_map<std::string, double> module_params;
        process_packet(packet_data, module_params);

        for (auto& module_param : module_params) {
            if (rapidq_module::module_name_map.find(module_param.first) == rapidq_module::module_name_map.end()) {
                SC_REPORT_INFO_VERB("Model", ("Module name: " + module_param.first + " not found").c_str(), SC_DEBUG);
            } else {
                params[rapidq_module::module_name_map[module_param.first]] = module_param.second;
            }
        }
        return true;
    }
    return false;
}

void source_trace::thread_process() {
    tlm::tlm_generic_payload* trans;
    rapidq_extension* ext;
    trace_extension* trace_ext;

    char* data;

    sc_time delay = SC_ZERO_TIME;
    sc_time prev, next = SC_ZERO_TIME;

    int i = 0;
    while(true) {
        std::unordered_map<unsigned, double> parsed_params;
        if (!parse_line(parsed_params)) {
            break;
        }

        prev = sc_time_stamp() + delay;

        trans = rapidq_module::mm.malloc();
        trans->get_extension(ext);
        trans->get_extension(trace_ext);
        if (trace_ext == 0) {
            trace_ext = new trace_extension();
            trans->set_auto_extension(trace_ext);
        }
        trace_ext->params = std::move(parsed_params);

        data = new char[4];
        *((unsigned*) data) = 0xDEADBEEF;

        ext->source_id.push_back(module_id);
        ext->latency_recorder.push_back(&latency_recorder);

        // Initialize 8 out of the 10 attributes, byte_enable_length and extensions being unused
        trans->set_command(tlm::TLM_WRITE_COMMAND);
        trans->set_address(0);
        trans->set_data_ptr(reinterpret_cast<unsigned char*>(data));
        trans->set_data_length(4);
        trans->set_streaming_width(4); // = data_length to indicate no streaming
        trans->set_byte_enable_ptr(0); // 0 indicates unused
        trans->set_dmi_allowed(false); // Mandatory initial value
        trans->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE); // Mandatory initial value

        ext->birth_time = sc_time_stamp() + delay;
        ext->transaction_id = total_packets_sent;

        MODEL_REPORT(SC_DEBUG) << "trans = { " << std::hex << i
            << " } , delay = " << delay << std::endl;

        socket->b_transport(*trans, delay);  // Blocking transport call

        // Initiator obliged to check response status and delay
        if (trans->is_response_error()) {
            SC_REPORT_ERROR("TLM-2", "Response error from b_transport");
        }

        // Calculate time to next transaction
        double interval = trace_ext->params[module_id];
        next = prev + sc_core::sc_time::from_seconds(interval);
        throughput_recorder.record_event(sc_time_stamp() + delay, interval);

        trans->release();

        if (!is_open_system) next = std::max(next, sc_time_stamp() + delay);
        while (next < sc_time_stamp() + delay) {
            // Read the next packet from the trace file
            std::unordered_map<unsigned, double> module_params;
            if (!parse_line(module_params)) {
                break;
            }

            char msg[100];
            sprintf(msg, "Packet Dropped by %s at %s", name(), sc_time_stamp().to_string().c_str());
            MODEL_REPORT(SC_FULL) << msg << std::endl;
            total_packets_dropped++;

            drop_rate_recorder.record_event(next, module_params[module_id]);
            next += sc_core::sc_time::from_seconds(module_params[module_id]);
        }

        update_packets_sent(sc_time_stamp() + delay, next - prev);
        delay = next - sc_time_stamp();
    }

    set_module_done(true);
}

source_trace::source_trace(sc_core::sc_module_name name, std::string filename,
    bool is_open_system, unsigned int avg_window)
: rapidq_module(name)
, avg_window("avg_window", avg_window, file_prefix)
, inst_throughput_recorder(file_prefix, "inst_throughput", SC_FULL)
, latency_recorder(file_prefix, "latency", SC_HIGH)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::DOUBLE)
, drop_rate_recorder(this->name(), "drop_rate", SC_MEDIUM, recorder::data_type::DOUBLE)
, is_open_system(is_open_system)
, socket("socket", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing source_trace module" << std::endl;
    set_module_type(type::RAPIDQ_SOURCE);

    trace_file.open(filename);
    if (!trace_file.is_open()) {
        SC_REPORT_ERROR("Model", "Trace file not found");
    }
    // Read header from trace file csv into trace_fields
    std::string line;
    std::getline(trace_file, line);
    // Remove any endline or carriage return characters
    line.erase(std::remove(line.begin(), line.end(), '\n'), line.end());
    line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());

    size_t start = 0;
    while (start != std::string::npos) {
        size_t end = line.find(',', start);
        std::string field = line.substr(start, end - start);;
        start = (end == std::string::npos) ? end : end + 1;
        trace_fields.push_back(field);
    }

    SC_THREAD(thread_process);
    // sensitive << clk_in.pos();

    throughput_recorder.add_stats<double>({recorder::stat_type::THROUGHPUT});
    drop_rate_recorder.add_stats<double>({recorder::stat_type::THROUGHPUT, recorder::stat_type::SUM, recorder::stat_type::MEAN});
}

source_trace::~source_trace() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing source_trace module" << std::endl;
    delete distribution;
}
