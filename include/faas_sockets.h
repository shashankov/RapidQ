#pragma once

#include "faas_module.h"
#include <vector>

#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/multi_passthrough_initiator_socket.h>
#include <tlm_utils/multi_passthrough_target_socket.h>

template <unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          int N = 1,
          sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class faas_initiator_socket
    : public tlm::tlm_initiator_socket<BUSWIDTH, TYPES, N, POL>
{
    faas_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm::tlm_initiator_socket<BUSWIDTH,TYPES,N,POL> socket;
public:
    faas_initiator_socket() : socket() {};
    explicit faas_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_initiator_socket(const char* name, faas_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_module = s.get_module();
    }

    inline void set_module(faas_module *m) { initiator_module = m; }
    inline void override_target_module(faas_module *m) { target_module = m; }
    inline faas_module *get_module() { return initiator_module; }
    inline faas_module *get_target_module() { return target_module; }
};

template <unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          int N = 1,
          sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class faas_target_socket
    : public tlm::tlm_target_socket<BUSWIDTH, TYPES, N, POL>
{
    faas_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm::tlm_target_socket<BUSWIDTH,TYPES,N,POL> socket;
public:
    faas_target_socket() : socket() {};
    explicit faas_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_target_socket(const char* name, faas_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_module = s.get_module();
    }

    inline void set_module(faas_module *m) { target_module = m; }
    inline void override_initiator_module(faas_module *m) { initiator_module = m; }
    inline faas_module *get_initiator_module() { return initiator_module; }
    inline faas_module *get_module() { return target_module; }
};

template< typename MODULE, unsigned int BUSWIDTH = 32
        , typename TYPES = tlm::tlm_base_protocol_types >
class faas_simple_initiator_socket
    : public tlm_utils::simple_initiator_socket<MODULE,BUSWIDTH,TYPES>
{
    faas_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm_utils::simple_initiator_socket<MODULE,BUSWIDTH,TYPES> socket;
public:
    faas_simple_initiator_socket() : socket() {};
    explicit faas_simple_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_simple_initiator_socket(const char* name, faas_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_module = s.get_module();
    }

    inline void set_module(faas_module *m) { initiator_module = m; }
    inline void override_target_module(faas_module *m) { target_module = m; }
    inline faas_module *get_module() { return initiator_module; }
    inline faas_module *get_target_module() { return target_module; }
};

template< typename MODULE, unsigned int BUSWIDTH = 32
        , typename TYPES = tlm::tlm_base_protocol_types >
class faas_simple_target_socket
    : public tlm_utils::simple_target_socket<MODULE,BUSWIDTH,TYPES>
{
    faas_module *initiator_module = nullptr, *target_module = nullptr;
    typedef tlm_utils::simple_target_socket<MODULE,BUSWIDTH,TYPES> socket;
public:
    faas_simple_target_socket() : socket() {};
    explicit faas_simple_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_simple_target_socket(const char* name, faas_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_module = s.get_module();
    }

    inline void set_module(faas_module *m) { target_module = m; }
    inline void override_initiator_module(faas_module *m) { initiator_module = m; }
    inline faas_module *get_initiator_module() { return initiator_module; }
    inline faas_module *get_module() { return target_module; }
};

template <typename MODULE,
          unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          unsigned int N=0, sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class faas_multi_passthrough_initiator_socket
    : public tlm_utils::multi_passthrough_initiator_socket<MODULE,BUSWIDTH,TYPES,N,POL>
{
    typedef tlm_utils::multi_passthrough_initiator_socket<MODULE,BUSWIDTH,TYPES,N,POL> socket;

    std::vector<faas_module*> target_modules;
    faas_module *initiator_module = nullptr;
public:
    faas_multi_passthrough_initiator_socket() : socket() {};
    explicit faas_multi_passthrough_initiator_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_multi_passthrough_initiator_socket(const char* name, faas_module *m)
    : socket(name)
    , initiator_module(m) {}

    template <typename target_socket>
    void bind(target_socket& s) {
        this->socket::bind(s);
        target_modules.push_back(s.get_module());
    }

    void set_module(faas_module *m) { initiator_module = m; }
    faas_module *get_module() { return initiator_module; }
    std::vector<faas_module*> get_target_modules() { return target_modules; }
};

template <typename MODULE,
          unsigned int BUSWIDTH = 32,
          typename TYPES = tlm::tlm_base_protocol_types,
          unsigned int N=0, sc_core::sc_port_policy POL = sc_core::SC_ONE_OR_MORE_BOUND>
class faas_multi_passthrough_target_socket
    : public tlm_utils::multi_passthrough_target_socket<MODULE,BUSWIDTH,TYPES,N,POL>
{
    typedef tlm_utils::multi_passthrough_target_socket<MODULE,BUSWIDTH,TYPES,N,POL> socket;

    std::vector<faas_module*> initiator_modules;
    faas_module *target_module = nullptr;
public:
    faas_multi_passthrough_target_socket() : socket() {};
    explicit faas_multi_passthrough_target_socket(sc_core::sc_module_name name) : socket(name) {};
    explicit faas_multi_passthrough_target_socket(const char* name, faas_module *m)
    : socket(name)
    , target_module(m) {}

    template <typename initiator_socket>
    void bind(initiator_socket& s) {
        this->socket::bind(s);
        initiator_modules.push_back(s.get_module());
    }

    void set_module(faas_module *m) { target_module = m; }
    std::vector<faas_module*> get_initiator_modules() { return initiator_modules; }
    faas_module *get_module() { return target_module; }
};
