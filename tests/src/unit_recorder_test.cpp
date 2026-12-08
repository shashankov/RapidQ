#include "rapidq.h"
#include "recorder.h"
#include "property.h"
#include "trace.h"
#include "distribution/rapidq_on_off.h"
#include "source_mm.h"
#include "server.h"
#include "sink.h"

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

static std::string read_file_str(const std::string& path) {
    std::ifstream f(path);
    assert(f.is_open());
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

SC_MODULE(WindowTop) {
    source_mm *src;
    server *srv;
    sink *dst;

    SC_CTOR(WindowTop) {
        src = new source_mm("src", "1", 6, 2);
        src->replace_distribution("constant", "1");
        srv = new server("srv", "2");
        srv->replace_distribution("constant", "2");
        dst = new sink("dst", "-1");
        src->socket.bind(srv->target);
        srv->initiator.bind(dst->socket);
    }

    ~WindowTop() {
        delete src;
        delete srv;
        delete dst;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_NONE);
    const std::string out_dir = "./outputs/unit_recorder_out";
    rapidq::set_output_dir(out_dir.c_str());
    sc_set_time_resolution(1, SC_MS);
    rapidq::set_global_seed(12345);

    // 1. Empty recorder_map produces valid JSON
    rapidq::print_stats("empty_stats");
    {
        std::string js = read_file_str(out_dir + "/empty_stats.pretty.json");
        assert(js.find("\"modules\": []") != std::string::npos);
    }

    // 2. property::set logs old value before new value
    {
        sc_report_handler::set_verbosity_level(SC_FULL);
        property<int> prop("prop", 10, "unit_prop");
        prop.set(25);
    }
    sc_report_handler::set_verbosity_level(SC_NONE);
    {
        std::ifstream pf(out_dir + "/unit_prop_prop.dat");
        std::string l1, l2;
        assert(std::getline(pf, l1) && l1 == "0,10,10");
        assert(std::getline(pf, l2) && l2 == "0,25,25");
    }

    // 3. recorder MIN, MAX, SUM, MEAN, VAR, STD, multiple GT/LT modifiers
    {
        recorder r("unit_rec", "lat", SC_NONE, recorder::data_type::DOUBLE);
        r.add_stat<double>(recorder::stat_type::MIN);
        r.add_stat<double>(recorder::stat_type::MAX);
        r.add_stat<double>(recorder::stat_type::STD);
        r.add_stat<double>(recorder::stat_type::MEAN);
        r.add_stat<double, double>(recorder::stat_type::MEAN, recorder::modifier_type::GT, {5.0});
        r.add_stat<double, double>(recorder::stat_type::SUM, recorder::modifier_type::GT, {15.0});
        r.add_stat<double, double>(recorder::stat_type::MIN, recorder::modifier_type::LT, {10.0});

        r.record_event(sc_time(1, SC_SEC), 2.0);
        r.record_event(sc_time(2, SC_SEC), 10.0);
        r.record_event(sc_time(3, SC_SEC), 20.0);

        assert(std::abs(r.get_stat("min") - 2.0) < 1e-9);
        assert(std::abs(r.get_stat("max") - 20.0) < 1e-9);
        assert(std::abs(r.get_stat("sum") - 32.0) < 1e-9);
        assert(std::abs(r.get_stat("mean") - (32.0 / 3.0)) < 1e-9);
        assert(std::abs(r.get_stat("count") - 3.0) < 1e-9);

        std::string js = r.get_stats();
        assert(js.find("\"type\":\"mean\",\"modifier\":\"greater than\",\"value\":15.000000") != std::string::npos);
        assert(js.find("\"type\":\"sum\",\"modifier\":\"greater than\",\"value\":20.000000") != std::string::npos);
        assert(js.find("\"type\":\"min\",\"modifier\":\"less than\",\"value\":2.000000") != std::string::npos);
    }

    // 4. trace CSV helpers & rapidq_on_off default constructor + set_param
    {
        auto dvals = trace::read_double_csv_util("1.25,2.5,3.75");
        assert(dvals.size() == 3);
        auto it = dvals.begin();
        assert(std::abs(*it++ - 1.25) < 1e-9);
        assert(std::abs(*it++ - 2.5) < 1e-9);
        assert(std::abs(*it++ - 3.75) < 1e-9);

        auto fvals = trace::read_float_csv_util("0.5,1.5");
        assert(fvals.size() == 2);
        auto fit = fvals.begin();
        assert(std::abs(*fit++ - 0.5f) < 1e-6);
        assert(std::abs(*fit++ - 1.5f) < 1e-6);

        rapidq_on_off dist;
        dist.set_param("10,1,0.5,0.5");
        std::default_random_engine rng(42);
        assert(dist(rng) >= 0.0);
    }

    // 5. TIME_AVERAGE across clear_stats() and windowed_stats = true
    WindowTop top("top");
    recorder tavg_rec("unit_tavg", "util", SC_NONE, recorder::data_type::TAVG);
    tavg_rec.add_stat<uint64_t>(recorder::stat_type::TIME_AVERAGE);

    // Run 2s windows while tavg_rec is busy from t=0 -> tavg == 1.0 in final window
    tavg_rec.record_event(SC_ZERO_TIME, (uint64_t)1);
    rapidq::run_simulation(sc_time(2, SC_SEC), 5, 0, true);

    // After simulation ends (at <= 6s), stats.json must not be blank
    std::string final_js = read_file_str(out_dir + "/stats.pretty.json");
    assert(final_js.find("\"name\": \"top.dst\"") != std::string::npos);
    assert(final_js.find("\"name\": \"stats_0.json\"") == std::string::npos);
    std::string w0_js = read_file_str(out_dir + "/stats_0.pretty.json");
    assert(w0_js.find("\"name\": \"top.dst\"") != std::string::npos);

    // Verify TIME_AVERAGE across clear_stats() with no new events (count == 0)
    assert(std::abs(tavg_rec.get_stat("time average") - 1.0) < 1e-9);

    std::cout << "unit_recorder_test PASSED" << std::endl;
    return 0;
}
