#include "parallel_server.h"
#include <list>

void parallel_server::create_distribution() {
    // Initialize distribution
    double p = throughput;

    MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << std::endl;

    if (distribution != nullptr) {
        delete distribution;
    }
    distribution = new std::exponential_distribution<double>(p);
}

void parallel_server::start_of_simulation() {
    // Initialize distribution
    create_distribution();
}

void parallel_server::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "Receive trans delay = " << delay << std::endl;

    // Need to wait for previous transaction to complete
    wait(delay);
    if (ongoing_transactions_count++ >= parallelism) {
        wait(transaction_done);
    }

    // Copy the transaction to be sent
    if (trans.has_mm()) {
        ongoing_transactions.notify(trans, sc_core::sc_time::from_seconds((*distribution)(generator)));
        trans.acquire();
        // std::cout << "Recv: " << current_transaction->get_ref_count() << std::endl;
    } else {
        tlm::tlm_generic_payload* current_transaction = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        current_transaction->set_data_ptr(data_copy);
        current_transaction->deep_copy_from(trans);

        ongoing_transactions.notify(*current_transaction, sc_core::sc_time::from_seconds((*distribution)(generator)));
    }

    total_packets_received++;
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void parallel_server::send_process() {
    sc_core::sc_event& transaction_ready = ongoing_transactions.get_event();
    sc_core::sc_time delay = SC_ZERO_TIME;

    while (true) {
        wait(transaction_ready);

        tlm::tlm_generic_payload* current_transaction;

        while((current_transaction = ongoing_transactions.get_next_transaction()) != nullptr) {   
            MODEL_REPORT(SC_DEBUG) << "Send trans delay = " << delay << std::endl;
         
            current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
            initiator->b_transport(*current_transaction, delay);

            wait(delay);
            ongoing_transactions_count--;
         
            if (current_transaction->has_mm()) {
                current_transaction->release();
            } else {
                delete current_transaction->get_data_ptr();
                delete current_transaction;
            }

            transaction_done.notify();
        }
    }
}

void parallel_server::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"throughput", std::to_string(total_packets_received/sc_time_stamp().to_seconds())}
    });

    for(auto& transaction : ongoing_transactions.m_scheduled_events) {
        if (transaction.second->has_mm()) {
            transaction.second->release();
        } else {
            delete transaction.second->get_data_ptr();
            delete transaction.second;
        }
    }
}


int parallel_server::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        throughput.set(atof(value.c_str()));

        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << throughput << std::endl;
        create_distribution();
    } else if (strcmp(name.c_str(), "parallelism") == 0) {
        parallelism.set(atoi(value.c_str()));

        MODEL_REPORT(SC_HIGH) << "Setting parallelism to " << parallelism << std::endl;
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

parallel_server::parallel_server(sc_module_name name, double throughput, unsigned parallelism)
: faas_module(name)
, throughput("throughput", throughput, file_prefix)
, parallelism("parallelism", parallelism, file_prefix)
, ongoing_transactions("ongoing_transactions")
, target("target")
, initiator("initiator") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing parallel_server module" << std::endl;
    module_map.emplace_back(FAAS_PARALLEL_SERVER, this);

    generator.seed(time(NULL) + module_map.size());

    target.register_b_transport(this, &parallel_server::packet_received);
    SC_THREAD(send_process);
}

parallel_server::~parallel_server() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing parallel_server module" << std::endl;
}
