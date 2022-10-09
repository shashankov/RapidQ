#pragma once

#include "systemc"
#include "tlm.h"
#include "tlm_utils/peq_with_get.h"

#include "property.h"
#include "recorder.h"
#include "trace.h"
#include "faas.h"
#include "faas_distribution.h"

#include <iostream>
#include <unordered_map>
#include <vector>
#include <queue>

class faas_mm_interface: public tlm::tlm_mm_interface {
    std::queue<tlm::tlm_generic_payload*> trans_pool;
public:
    tlm::tlm_generic_payload* malloc();
    void free(tlm::tlm_generic_payload* trans);

    faas_mm_interface();
    ~faas_mm_interface();
};

class routing_extension: public tlm::tlm_extension<routing_extension> {
public:
    std::unordered_map<unsigned, unsigned> routes;

    routing_extension() {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class faas_extension: public tlm::tlm_extension<faas_extension> {
public:
    unsigned source_id;
    sc_core::sc_time birth_time;
    recorder *latency_recorder;
    unsigned int transaction_id;

    faas_extension() : transaction_id(0) {}
    faas_extension(unsigned int id) : transaction_id(id) {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class faas_module: public sc_core::sc_module {
private:
    friend class trace;

protected:
    enum class type {
        FAAS_SOURCE,
        FAAS_CLOSED_SOURCE,
        FAAS_SINK,
        FAAS_SERVER,
        FAAS_PARALLEL_SERVER,
        FAAS_FIFO,
        FAAS_MONITOR,
        FAAS_MERGE,
        FAAS_FORK_OVERFLOW,
        FAAS_FORK_RR,
        FAAS_FORK_DD,
        FAAS_FORK_BURST,
        FAAS_ROUTE_MODIFIER,
        FAAS_CROSSBAR,
        FAAS_ROUTER,
        FAAS_ROUTING_TABLE,
        FAAS_DOUBLE_RING
    };

    static faas_mm_interface mm;

    static std::unordered_map<std::string, unsigned> module_name_map;
    static std::vector<std::pair<type, faas_module*>> module_map;
    static std::vector<bool> module_done_vec;
    static unsigned module_count;

    unsigned module_id;
    std::string file_prefix;

    std::default_random_engine generator;
    faas_distribution_base *distribution = nullptr;

    virtual int set_property(std::string name, std::string value);
    void set_module_done(bool done);

    void end_of_elaboration();

protected:
    Agnode_t *n;

public:
    void replace_distribution(const std::string& type_str, const std::string& param);
    void replace_distribution(const std::string& type_str);

    unsigned get_id();
    inline Agnode_t *get_node() { return n; }

    faas_module(sc_core::sc_module_name name, std::string file_prefix = "");
    virtual ~faas_module() {};
};
