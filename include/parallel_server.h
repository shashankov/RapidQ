#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "faas_module.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "tlm_utils/simple_initiator_socket.h"
#include "tlm_utils/simple_target_socket.h"
// #include "tlm_utils/peq_with_get.h"

#include <iostream>
#include <random>
#include <map>
#include "faas_distribution.h"

class parallel_server: public faas_module {
private:
    template <class PAYLOAD>
    class server_peq : public sc_core::sc_object
    {
    public:        
        typedef PAYLOAD transaction_type;
        typedef std::pair<const sc_core::sc_time, transaction_type*> pair_type;

        server_peq(const char* name) : sc_core::sc_object(name)
        {
        }

        void notify(transaction_type& trans, const sc_core::sc_time& t)
        {
            m_scheduled_events.insert(pair_type(t + sc_core::sc_time_stamp(), &trans));
            m_event.notify(t);
        }

        void notify(transaction_type& trans)
        {
            m_scheduled_events.insert(pair_type(sc_core::sc_time_stamp(), &trans));
            m_event.notify(); // immediate notification
        }

        // needs to be called until it returns 0
        transaction_type* get_next_transaction()
        {
            if (m_scheduled_events.empty()) {
                return 0;
            }

            sc_core::sc_time now = sc_core::sc_time_stamp();
            if (m_scheduled_events.begin()->first <= now) {
                transaction_type* trans = m_scheduled_events.begin()->second;
                m_scheduled_events.erase(m_scheduled_events.begin());
                return trans;
            }

            m_event.notify(m_scheduled_events.begin()->first - now);

            return 0;
        }

        sc_core::sc_event& get_event()
        {
            return m_event;
        }

        // Cancel all events from the event queue
        void cancel_all() {
            m_scheduled_events.clear();
            m_event.cancel();
        }

        std::multimap<const sc_core::sc_time, transaction_type*> m_scheduled_events;
        sc_core::sc_event m_event;
    };

    property<double> throughput;
    property<unsigned> parallelism;

    sc_event transaction_ready, transaction_done;

    std::default_random_engine generator;
    faas_distribution_base *distribution;

    unsigned total_packets_received = 0;

    server_peq<tlm::tlm_generic_payload> ongoing_transactions;
    unsigned ongoing_transactions_count = 0;
    // tlm::tlm_generic_payload* current_transaction = nullptr;

    void create_distribution();
    int set_property(std::string name, std::string value);

    virtual void start_of_simulation();
    virtual void end_of_simulation();

    virtual void packet_received(tlm::tlm_generic_payload& trans, sc_time& delay);
    void send_process();

public:
    SC_HAS_PROCESS(parallel_server);

    parallel_server(sc_module_name name, double throughput = 2, unsigned parallelism = 2);
    ~parallel_server();

    tlm_utils::simple_target_socket<parallel_server> target;
    tlm_utils::simple_initiator_socket<parallel_server> initiator;
};
