#include "parallel_server.h"
#include <list>

void parallel_server::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "Receive trans delay = " << delay << std::endl;

    // Need to wait for previous transaction to complete
    wait(delay);
    delay = SC_ZERO_TIME;
    while (ongoing_transactions_count >= parallelism) {
        wait(transaction_done);
    }
    ongoing_transactions_count++;

    set_module_done(false);

    trace_extension *trace_ext;
    trans.get_extension(trace_ext);
    sc_core::sc_time latency;
    if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
        latency = sc_core::sc_time::from_seconds(trace_ext->params[module_id]);
    } else {
        latency = sc_core::sc_time::from_seconds((*distribution)(generator));
    }

    // Copy the transaction to be sent
    if (trans.has_mm()) {
        ongoing_transactions.notify(trans, latency);
        trans.acquire();
        // std::cout << "Recv: " << current_transaction->get_ref_count() << std::endl;
    } else {
        tlm::tlm_generic_payload* current_transaction = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        current_transaction->set_data_ptr(data_copy);
        current_transaction->deep_copy_from(trans);

        ongoing_transactions.notify(*current_transaction, latency);
    }

    total_packets_received++;
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void parallel_server::send_process() {
    sc_core::sc_event& transaction_ready = ongoing_transactions.get_event();

    while (true) {
        wait(transaction_ready);

        tlm::tlm_generic_payload* current_transaction;

        while((current_transaction = ongoing_transactions.get_next_transaction()) != nullptr) {
            sc_core::sc_time delay = SC_ZERO_TIME;
            MODEL_REPORT(SC_DEBUG) << "Send trans delay = " << delay << std::endl;

            current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
            initiator->b_transport(*current_transaction, delay);

            wait(delay);
            ongoing_transactions_count--;

            if (current_transaction->has_mm()) {
                current_transaction->release();
            } else {
                delete[] current_transaction->get_data_ptr();
                delete current_transaction;
            }

            transaction_done.notify();
        }
        if (ongoing_transactions_count == 0) {
            set_module_done(true);
        }
    }
}

void parallel_server::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void parallel_server::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"throughput", std::to_string(total_packets_received/sc_time_stamp().to_seconds())}
    });

    tlm::tlm_generic_payload* transaction;
    while((transaction = ongoing_transactions.get_next_transaction()) != nullptr) {
        if (transaction->has_mm()) {
            transaction->release();
        } else {
            delete[] transaction->get_data_ptr();
            delete transaction;
        }
    }
}


int parallel_server::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << value << std::endl;
        distribution->set_param(value);
    } else if (strcmp(name.c_str(), "distribution") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting distribution to " << value << std::endl;
        replace_distribution(value);
    } else if (strcmp(name.c_str(), "parallelism") == 0) {
        parallelism.set(atoi(value.c_str()));

        MODEL_REPORT(SC_HIGH) << "Setting parallelism to " << parallelism << std::endl;
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

parallel_server::parallel_server(sc_module_name name, std::string throughput, unsigned parallelism)
: rapidq_module(name)
, parallelism("parallelism", parallelism, file_prefix)
, ongoing_transactions("ongoing_transactions")
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing parallel_server module" << std::endl;
    set_module_type(type::RAPIDQ_PARALLEL_SERVER);

    distribution = rapidq_distribution_base::create_distribution("exponential", throughput);

    target.register_b_transport(this, &parallel_server::packet_received);
    SC_THREAD(send_process);
}

parallel_server::~parallel_server() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing parallel_server module" << std::endl;
    delete distribution;
}
