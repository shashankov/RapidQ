#pragma once

#ifndef SC_INCLUDE_DYNAMIC_PROCESSES
#define SC_INCLUDE_DYNAMIC_PROCESSES
#endif

#include "systemc"
#include "tlm.h"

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

class trace_extension: public tlm::tlm_extension<trace_extension> {
public:
    std::unordered_map<unsigned, double> params;

    trace_extension() {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class faas_extension: public tlm::tlm_extension<faas_extension> {
public:
    std::vector<unsigned> source_id;
    sc_core::sc_time birth_time;
    std::vector<recorder*> latency_recorder;
    unsigned int transaction_id;

    faas_extension() : transaction_id(0) {}
    faas_extension(unsigned int id) : transaction_id(id) {}

    virtual tlm::tlm_extension_base* clone() const;
    virtual void copy_from(tlm::tlm_extension_base const &ext);
};

class faas_module: public sc_core::sc_module {
private:
    friend class trace;
    friend class faas;

protected:
    enum class type {
        FAAS_SOURCE,
        FAAS_CLOSED_SOURCE,
        FAAS_SINK,
        FAAS_SERVER,
        FAAS_PIPELINED_SERVER,
        FAAS_PARALLEL_SERVER,
        FAAS_FUSION_SERVER,
        FAAS_FIFO,
        FAAS_MONITOR,
        FAAS_MERGE,
        FAAS_FORK_OVERFLOW,
        FAAS_FORK_RR,
        FAAS_FORK_DD,
        FAAS_FORK_BURST,
        FAAS_ROUTE_MODIFIER,
        FAAS_ROUTE_MODIFIER_RR,
        FAAS_STOCHASTIC_ROUTE_MODIFIER,
        FAAS_CROSSBAR,
        FAAS_ROUTER,
        FAAS_ROUTING_TABLE,
        FAAS_DOUBLE_RING,
        FAAS_MESH_2D,
        FAAS_REPLICATE,
        FAAS_STAGE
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

    template <typename T>
    int add_stat(std::string name, recorder::stat_type type, recorder::modifier_type mod = recorder::modifier_type::NONE , std::initializer_list<T> params = {}) {
        SC_REPORT_WARNING("Not Implemented", "add_stat() not implemented");

        return -1;
    }
    void set_module_done(bool done);
    inline void set_module_type(type t) { module_map[module_id] = std::make_pair(t, this); }

    void before_end_of_elaboration();

protected:
    Agnode_t *n = nullptr;

public:
    void replace_distribution(const std::string& type_str, const std::string& param);
    void replace_distribution(const std::string& type_str);

    unsigned get_id();
    inline const Agedge_t *make_edge(Agnode_t *m) { return agedge(faas::g, m, n, 0, 1); }
    inline void delete_node() { agdelnode(faas::g, n); n = nullptr; }
    inline void add_to_subgraph(Agraph_t *sub_graph) { n = agsubnode(sub_graph, n, 1); }

    faas_module(sc_core::sc_module_name name, std::string file_prefix = "");
    virtual ~faas_module() {};

    static bool are_all_modules_done();
};
