// Abdulkadir U. - 2026/12/30
// Google Gemini

// Include
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// Import
import core.sys.hardware.os;
import core.charset.utf;
import core.threadpool;

import dev.logger.levels;
import dev.logger.output;
import dev.logger.output.consoleout;
import dev.logger.output.fileout;
import dev.logger;

namespace test_pool_threadpool_full
{
    namespace fs = std::filesystem;

    using core::sys::hardware::os::get_name_os;
    using core::threadpool::LookupStatus;
    using core::threadpool::ThreadPool;
    using core::threadpool::ctid_t;
    using core::threadpool::general_job_ctid;

    using dev::logger::Logger;
    using dev::logger::levels::level_t;
    using dev::logger::output::consoleout::ConsoleOut;
    using dev::logger::output::fileout::FileOut;

    struct PoolTestStats
    {
        std::size_t passed = 0;
        std::size_t failed = 0;
        std::mutex mtx;
    };

    template <typename LoggerT>
    void record_case(
        LoggerT& arg_logger,
        PoolTestStats& arg_stats,
        std::string_view arg_name,
        bool arg_ok,
        std::string_view arg_detail = {}
    )
    {
        std::lock_guard<std::mutex> lock(arg_stats.mtx);
        if (arg_ok)
        {
            ++arg_stats.passed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Succ, "ThreadPool", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Succ, "ThreadPool", std::format("{} ({})", arg_name, arg_detail));
        }
        else
        {
            ++arg_stats.failed;
            if (arg_detail.empty())
                arg_logger.write(level_t::Err, "ThreadPool", std::format("{}", arg_name));
            else
                arg_logger.write(level_t::Err, "ThreadPool", std::format("{} -> {}", arg_name, arg_detail));
        }
    }

    template <typename LoggerT>
    void test_single_thread_pool(LoggerT& arg_logger, PoolTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Single-Pool", "Tekli thread (0->1 fallback ve 1 worker) testleri basladi.");

        ThreadPool tmp_zero_pool(0);
        record_case(
            arg_logger,
            arg_stats,
            "zero_count_falls_back_to_one_worker",
            tmp_zero_pool.is_running() && tmp_zero_pool.get_thread_count() == 1,
            std::format("workers={}", tmp_zero_pool.get_thread_count())
        );

        ThreadPool tmp_single(1);
        std::mutex tmp_ids_mtx;
        std::set<std::thread::id> tmp_seen_ids;
        std::atomic<int> tmp_counter { 0 };

        for (int i = 0; i < 6; ++i)
        {
            tmp_single.enqueue([&, i] {
                {
                    std::lock_guard<std::mutex> lk(tmp_ids_mtx);
                    tmp_seen_ids.insert(std::this_thread::get_id());
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                tmp_counter.fetch_add(1, std::memory_order_relaxed);
                arg_logger.write(level_t::Info, "Single-Pool", std::format("is={} tamamlandi", i));
            }, 10);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(120));
        tmp_single.stop();

        record_case(
            arg_logger,
            arg_stats,
            "single_worker_executes_all_on_one_tid",
            tmp_counter.load() == 6 && tmp_seen_ids.size() == 1 && !tmp_single.is_running(),
            std::format("done={}/6, unique_tids={}", tmp_counter.load(), tmp_seen_ids.size())
        );
    }

    template <typename LoggerT>
    void test_multi_thread_distribution(LoggerT& arg_logger, PoolTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Multi-Pool", "Coklu thread dagilim ve eszamanli calisma testi basladi.");

        constexpr std::size_t tmp_workers = 4;
        ThreadPool tmp_pool(tmp_workers);

        std::atomic<int> tmp_arrived { 0 };
        std::atomic<bool> tmp_go { false };
        std::mutex tmp_mtx;
        std::set<std::thread::id> tmp_distinct_tids;

        for (std::size_t i = 0; i < tmp_workers; ++i)
        {
            tmp_pool.enqueue([&] {
                const auto tid = std::this_thread::get_id();
                {
                    std::lock_guard<std::mutex> lk(tmp_mtx);
                    tmp_distinct_tids.insert(tid);
                }
                tmp_arrived.fetch_add(1, std::memory_order_acq_rel);
                while (!tmp_go.load(std::memory_order_acquire))
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }, 50);
        }

        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
        while (tmp_arrived.load(std::memory_order_acquire) < static_cast<int>(tmp_workers) &&
               std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }

        tmp_go.store(true, std::memory_order_release);
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        tmp_pool.stop();

        const bool tmp_multi_ok =
            tmp_arrived.load() == static_cast<int>(tmp_workers) &&
            (tmp_workers == 1 || tmp_distinct_tids.size() >= 2);

        record_case(
            arg_logger,
            arg_stats,
            "multi_worker_distinct_thread_ids",
            tmp_multi_ok,
            std::format("arrived={}/{}, unique_tids={}", tmp_arrived.load(), tmp_workers, tmp_distinct_tids.size())
        );
    }

    template <typename LoggerT>
    void test_general_job_protection(LoggerT& arg_logger, PoolTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "General-Job", "ctid=0 koruma ve LookupStatus testleri basladi.");

        ThreadPool tmp_pool(4);
        record_case(
            arg_logger,
            arg_stats,
            "no_general_job_initially",
            tmp_pool.has_ctid(general_job_ctid) == LookupStatus::NoGeneralJob
        );

        std::atomic<bool> tmp_done { false };
        tmp_pool.enqueue([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(80));
            tmp_done.store(true, std::memory_order_release);
        }, general_job_ctid);

        const bool tmp_stop_blocked = !tmp_pool.stop_by_ctid(general_job_ctid);
        const bool tmp_kill_blocked = !tmp_pool.kill_thread(general_job_ctid);
        const auto tmp_status = tmp_pool.has_ctid(general_job_ctid);

        record_case(
            arg_logger,
            arg_stats,
            "general_job_protected_from_stop_and_kill",
            tmp_stop_blocked && tmp_kill_blocked && tmp_status == LookupStatus::GeneralJobOnly
        );

        while (!tmp_done.load(std::memory_order_acquire))
            std::this_thread::sleep_for(std::chrono::milliseconds(10));

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        record_case(
            arg_logger,
            arg_stats,
            "general_job_completes_and_clears",
            tmp_pool.has_ctid(general_job_ctid) == LookupStatus::NoGeneralJob
        );
    }

    template <typename LoggerT>
    void test_ctid_controls_and_lookups(LoggerT& arg_logger, PoolTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "CTID-Control", "dequeue, stop_by_ctid, kill_thread, stop(tid) testleri basladi.");

        constexpr std::size_t tmp_workers = 4;
        ThreadPool tmp_pool(tmp_workers);
        constexpr ctid_t tmp_ctid_a = 101;
        constexpr ctid_t tmp_ctid_b = 202;
        constexpr ctid_t tmp_ctid_c = 303;

        std::atomic<int> tmp_ready { 0 };
        std::atomic<bool> tmp_release { false };
        std::atomic<std::thread::id> tmp_a_tid {};
        std::atomic<bool> tmp_b_ran { false };
        std::atomic<bool> tmp_c_ran { false };

        for (std::size_t i = 0; i < tmp_workers; ++i)
        {
            tmp_pool.enqueue([&, i] {
                if (i == 0)
                    tmp_a_tid.store(std::this_thread::get_id(), std::memory_order_release);
                tmp_ready.fetch_add(1, std::memory_order_acq_rel);
                while (!tmp_release.load(std::memory_order_acquire))
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }, tmp_ctid_a);
        }

        while (tmp_ready.load(std::memory_order_acquire) < static_cast<int>(tmp_workers))
            std::this_thread::sleep_for(std::chrono::milliseconds(2));

        const std::thread::id tmp_active_tid = tmp_a_tid.load(std::memory_order_acquire);
        record_case(
            arg_logger,
            arg_stats,
            "active_tid_lookup",
            tmp_pool.has_id(tmp_active_tid) && tmp_pool.get_thread_ctid(tmp_active_tid) == tmp_ctid_a,
            std::format("ctid={}", tmp_pool.get_thread_ctid(tmp_active_tid))
        );

        tmp_pool.enqueue([&] { tmp_b_ran.store(true, std::memory_order_release); }, tmp_ctid_b);
        tmp_pool.enqueue([&] { tmp_c_ran.store(true, std::memory_order_release); }, tmp_ctid_c);

        const bool tmp_dequeued = tmp_pool.dequeue(tmp_ctid_b);
        const bool tmp_killed_c = tmp_pool.kill_thread(tmp_ctid_c);

        tmp_release.store(true, std::memory_order_release);
        std::this_thread::sleep_for(std::chrono::milliseconds(80));

        record_case(
            arg_logger,
            arg_stats,
            "dequeue_and_kill_pending_ctid_jobs",
            tmp_dequeued && tmp_killed_c &&
            !tmp_b_ran.load(std::memory_order_acquire) &&
            !tmp_c_ran.load(std::memory_order_acquire) &&
            tmp_pool.has_ctid(tmp_ctid_b) == LookupStatus::NotFound &&
            tmp_pool.has_ctid(tmp_ctid_c) == LookupStatus::NotFound
        );

        std::vector<std::thread::id> tmp_ids { tmp_active_tid };
        tmp_pool.stop(tmp_ids);
        record_case(arg_logger, arg_stats, "stop_by_tid_list_safe", tmp_pool.is_running());

        record_case(
            arg_logger,
            arg_stats,
            "missing_ctid_not_found",
            tmp_pool.has_ctid(999999) == LookupStatus::NotFound
        );
    }

    template <typename LoggerT>
    void test_concurrent_stress_and_crash(LoggerT& arg_logger, PoolTestStats& arg_stats)
    {
        arg_logger.write(level_t::Info, "Stress-Crash", "Eszamanli yukleme ve crashed() testi basladi.");

        std::atomic<std::size_t> tmp_done { 0 };
        {
            ThreadPool tmp_pool(4);
            constexpr std::size_t tmp_total = 128;

            std::thread tmp_producer([&] {
                for (std::size_t i = 0; i < tmp_total; ++i)
                {
                    const ctid_t cid = static_cast<ctid_t>(1000 + (i % 8));
                    tmp_pool.enqueue([&tmp_done] {
                        tmp_done.fetch_add(1, std::memory_order_relaxed);
                    }, cid);
                }
            });

            std::thread tmp_observer([&] {
                for (int i = 0; i < 20; ++i)
                {
                    (void)tmp_pool.has_ctid(1001);
                    (void)tmp_pool.get_thread_count();
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                }
            });

            tmp_producer.join();
            tmp_observer.join();

            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            while (tmp_done.load(std::memory_order_acquire) < tmp_total &&
                   std::chrono::steady_clock::now() < deadline)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }

            tmp_pool.stop();
            record_case(
                arg_logger,
                arg_stats,
                "concurrent_stress_128_tasks",
                tmp_done.load() == tmp_total && !tmp_pool.is_running(),
                std::format("done={}/{}", tmp_done.load(), tmp_total)
            );
        }

        // Izole crash testi: en sonda calisir (sinyal bayragi sonraki havuzlari etkileyebilir)
        ThreadPool tmp_crash_pool(2);
        tmp_crash_pool.enqueue([] {
            throw std::runtime_error("simule edilmis worker cokmesi");
        }, 777);

        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        record_case(
            arg_logger,
            arg_stats,
            "uncaught_exception_triggers_crashed_stop",
            !tmp_crash_pool.is_running()
        );
    }
} // namespace test_pool_threadpool_full

int main()
{
    using namespace test_pool_threadpool_full;

    fs::create_directories("log");

    const std::string tmp_os_name { core::charset::utf::to_lower(get_name_os()) };
    const std::string tmp_outname = std::format("log/threadpool-{}", tmp_os_name);

    // namespace fmodes = dev::logger::output::fileout::fmodes;
    // Logger<ConsoleOut, FileOut<fmodes::OpenMode::New>> tmp_logger(tmp_outname);
    
    Logger<ConsoleOut, FileOut<>> tmp_logger(tmp_outname);

    tmp_logger.write(level_t::Info, "UTF-32", "Etiket kontrolu: 🚀😎🔥 | Turkce: ğüşıöçĞÜŞİÖÇ");

    PoolTestStats tmp_stats {};
    test_single_thread_pool(tmp_logger, tmp_stats);
    test_multi_thread_distribution(tmp_logger, tmp_stats);
    test_general_job_protection(tmp_logger, tmp_stats);
    test_ctid_controls_and_lookups(tmp_logger, tmp_stats);
    test_concurrent_stress_and_crash(tmp_logger, tmp_stats);

    tmp_logger.write(
        tmp_stats.failed == 0 ? level_t::Succ : level_t::Err,
        "Ozet",
        std::format("Basarili: {} | Hatali: {}", tmp_stats.passed, tmp_stats.failed)
    );

    tmp_logger.print();

    assert(tmp_stats.failed == 0);
    return 0;
}