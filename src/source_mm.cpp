#include "source_mm.h"
#include <algorithm>

void source_mm::update_packets_sent(sc_time curr_time, sc_time delay) {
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

void source_mm::start_of_simulation() {
    set_module_done(false);

    if (faas::is_graph_on() && n) socket.get_target_module()->make_edge(n);
}

int source_mm::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << value << std::endl;
        distribution->set_param(value);
    } else if (strcmp(name.c_str(), "distribution") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting distribution to " << value << std::endl;
        replace_distribution(value);
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

void source_mm::thread_process() {
    tlm::tlm_generic_payload* trans;
    faas_extension* ext;

    char* data;

    sc_time delay = SC_ZERO_TIME;
    sc_time prev, next = SC_ZERO_TIME;

    int i = 0;
    while(total_packets_sent != max_count) {
        prev = sc_time_stamp() + delay;

        trans = faas_module::mm.malloc();
        trans->get_extension(ext);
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

        trans->release();

        // Calculate time to next transaction
        next = prev + sc_core::sc_time::from_seconds((*distribution)(generator));
        while (next < sc_time_stamp() + delay) {
            char msg[100];
            sprintf(msg, "Packet Dropped by %s at %s", name(), sc_time_stamp().to_string().c_str());
            MODEL_REPORT(SC_FULL) << msg << std::endl;
            total_packets_dropped++;
            drop_rate_recorder.record_event(next, (uint64_t) 1);

            next += sc_core::sc_time::from_seconds((*distribution)(generator));
        }

        update_packets_sent(sc_time_stamp() + delay, next - prev);
        throughput_recorder.record_event(sc_time_stamp() + delay, (uint64_t) 1);
        delay = next - sc_time_stamp();
    }

    set_module_done(true);
}

source_mm::source_mm(sc_core::sc_module_name name, std::string throughput,
    unsigned long max_count, unsigned int avg_window)
: faas_module(name)
, max_count("max_count", max_count, file_prefix)
, avg_window("avg_window", avg_window, file_prefix)
, inst_throughput_recorder(file_prefix, "inst_throughput", SC_FULL)
, latency_recorder(file_prefix, "latency", SC_HIGH)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, drop_rate_recorder(this->name(), "drop_rate", SC_MEDIUM, recorder::data_type::SC_TIME)
, socket("socket", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing source_mm module" << std::endl;
    module_map.emplace_back(type::FAAS_SOURCE, this);

    distribution = faas_distribution_base::create_distribution("exponential", throughput);

    SC_THREAD(thread_process);
    // sensitive << clk_in.pos();

    throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT, recorder::stat_type::COUNT});
    drop_rate_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT, recorder::stat_type::COUNT});
}

source_mm::~source_mm() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing source_mm module" << std::endl;
    delete distribution;
}
