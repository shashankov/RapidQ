#include "closed_sys_source.h"
#include <algorithm>

void closed_sys_source::update_packets_sent(sc_time curr_time, sc_time delay) {
    total_packets_sent++;

    delay_log.push_back(delay);
    if (delay_log.size() >= avg_window) {
        delay_log.pop_front();

        inst_throughput_recorder.record_event(curr_time, ((double) avg_window /
            std::accumulate(delay_log.begin(), delay_log.end(), SC_ZERO_TIME).to_seconds()));

        // delay_log.clear();
    }

    current_time = curr_time;
}

void closed_sys_source::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    faas_extension* ext;
    trans.get_extension(ext);
    if (ext) {
        char msg[256];
        sprintf(msg, "%s,%d", this->name(),
            ext->transaction_id);

        // Does not support jobs with multiple sources
        ext->latency_recorder[0]->record_event(sc_time_stamp() + delay, (sc_time_stamp() + delay -
            ext->birth_time).to_seconds(), msg);
        latency_sum += (sc_time_stamp() + delay - ext->birth_time);
    }

    active_packets--;
    not_empty.notify(delay);

    total_packets_received++;
    recv_throughput_recorder.record_event(sc_time_stamp(), (uint64_t) 1);
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void closed_sys_source::start_of_simulation() {
    set_module_done(false);

    if (faas::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void closed_sys_source::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"latency", std::to_string(latency_sum.to_seconds()/total_packets_received)}
    });
}

int closed_sys_source::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "mpl") == 0) {
        mpl.set(atof(value.c_str()));

        MODEL_REPORT(SC_HIGH) << "Setting MPL to " << mpl << std::endl;
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

void closed_sys_source::thread_process() {
    tlm::tlm_generic_payload* trans;
    faas_extension* ext;

    char* data;

    sc_time delay = SC_ZERO_TIME, prev;

    int i = 0;
    while(total_packets_sent != max_count) {
        if (active_packets >= mpl) {
            wait();
        }
        prev = sc_time_stamp();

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
        ext->transaction_id++;

        MODEL_REPORT(SC_DEBUG) << "trans = { " << std::hex << i
            << " } , delay = " << delay << std::endl;

        initiator->b_transport(*trans, delay);  // Blocking transport call

        // Initiator obliged to check response status and delay
        if (trans->is_response_error()) {
            SC_REPORT_ERROR("TLM-2", "Response error from b_transport");
        }

        trans->release();

        wait(delay);
        delay = SC_ZERO_TIME;
        send_throughput_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        update_packets_sent(sc_time_stamp(), sc_time_stamp() - prev);
        active_packets++;
    }

    set_module_done(true);
}

closed_sys_source::closed_sys_source(sc_core::sc_module_name name, unsigned mpl,
    unsigned long max_count, unsigned int avg_window)
: faas_module(name)
, mpl("mpl", mpl, file_prefix)
, max_count("max_count", max_count, file_prefix)
, avg_window("avg_window", avg_window, file_prefix)
, inst_throughput_recorder(file_prefix, "inst_throughput", SC_FULL)
, latency_recorder(file_prefix, "latency", SC_HIGH)
, send_throughput_recorder(this->name(), "send_throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, recv_throughput_recorder(this->name(), "recv_throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, initiator("inititator", this)
, target("target", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing closed_sys_source module" << std::endl;
    module_map.emplace_back(type::FAAS_CLOSED_SOURCE, this);

    SC_THREAD(thread_process);
    sensitive << not_empty;

    target.register_b_transport(this, &closed_sys_source::packet_received);

    send_throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT, recorder::stat_type::COUNT});
    recv_throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT, recorder::stat_type::COUNT});
}

closed_sys_source::~closed_sys_source() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing closed_sys_source module" << std::endl;
}
