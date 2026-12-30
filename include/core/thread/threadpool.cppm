// Abdulkadir U. - 2026/12/30
module;

// Include
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Posix Thread
#if defined(_WIN32)
    #include <windows.h>
#elif defined(__linux__) || defined(__FreeBSD__)
    #include <pthread.h>
    #include <sched.h>
#endif

// Import
import core.crash;

// Module
export module core.threadpool;

// Namespace
export namespace core::threadpool
{
    // Using
    using core::crash::CrashHandler;

    using ctid_t = std::int64_t;
    constexpr ctid_t general_job_ctid = 0;

    // Enum
    enum class LookupStatus : std::uint8_t
    {
        Found,
        NotFound,
        GeneralJobOnly,
        NoGeneralJob
    };

    // Struct
    struct TaskItem
    {
        ctid_t ctid { general_job_ctid };
        std::function<void()> fn;
        std::shared_ptr<std::atomic<bool>> cancelled;
    };

    // Class
    class ThreadPool final : public virtual CrashHandler
    {
        private:
            std::vector<std::jthread> m_workers;
            std::deque<TaskItem> m_tasks;

            std::unordered_map<ctid_t, std::vector<std::shared_ptr<std::atomic<bool>>>> m_cancel_flags;
            std::unordered_map<std::thread::id, ctid_t> m_active_by_tid;

            mutable std::mutex m_mtx;
            std::condition_variable_any m_convar;

            std::atomic<bool> m_stop { false };
            std::atomic<std::size_t> m_rr_core { 0 };

        public:
            ThreadPool(const ThreadPool&) = delete;
            ThreadPool& operator=(const ThreadPool&) = delete;

            explicit ThreadPool(std::size_t arg_thread_count = std::thread::hardware_concurrency());
            ~ThreadPool() override;

            [[nodiscard]] bool is_running() const noexcept;
            [[nodiscard]] std::size_t get_thread_count() const noexcept;

            [[nodiscard]] LookupStatus has_ctid(ctid_t arg_ctid) const noexcept;
            [[nodiscard]] bool has_id(std::thread::id arg_tid) const noexcept;
            [[nodiscard]] ctid_t get_thread_ctid(std::thread::id arg_tid) const noexcept;

            void enqueue(std::function<void()> arg_func, ctid_t arg_ctid = general_job_ctid) noexcept;
            bool dequeue(ctid_t arg_ctid) noexcept;

            void stop() noexcept;
            void stop(const std::vector<std::thread::id>& arg_tid) noexcept;
            bool stop_by_ctid(ctid_t arg_ctid) noexcept;
            bool kill_thread(ctid_t arg_ctid) noexcept;

        private:
            void shutdown() noexcept;
            static void apply_worker_affinity(std::jthread::native_handle_type handle, std::size_t core_idx) noexcept;

        protected:
            void crashed() noexcept override;
    };

    /**
     * @brief ThreadPool
     *
     * Verilen cekirdek sayisi kadar kalici jthread worker baslatir; gecersiz (0) degerde
     * 1 worker kullanir. Her worker'i farkli cekirdege yaymaya calisir ve kuyruktan
     * ctid etiketli isleri ceker.
     *
     * @param size_t Thread Count
     */
    inline ThreadPool::ThreadPool(std::size_t arg_thread_count)
    {
        if (arg_thread_count == 0)
            arg_thread_count = 1;

        const std::size_t hw_cores = std::max<std::size_t>(1, std::thread::hardware_concurrency());
        this->m_workers.reserve(arg_thread_count);

        for (std::size_t tm_count = 0; tm_count < arg_thread_count; ++tm_count)
        {
            const std::size_t target_core = this->m_rr_core.fetch_add(1, std::memory_order_relaxed) % hw_cores;

            this->m_workers.emplace_back([this, target_core](std::stop_token st) {
                apply_worker_affinity(this->m_workers.back().native_handle(), target_core);

                while (true)
                {
                    TaskItem tm_item;

                    {
                        std::unique_lock<std::mutex> tm_lock(this->m_mtx);

                        this->m_convar.wait(tm_lock, st, [this] {
                            return this->m_stop.load(std::memory_order_acquire)
                                || CrashHandler::has_signal()
                                || !this->m_tasks.empty();
                        });

                        if (st.stop_requested() || this->m_stop.load(std::memory_order_acquire) || CrashHandler::has_signal())
                            break;

                        if (this->m_tasks.empty())
                            continue;

                        tm_item = std::move(this->m_tasks.front());
                        this->m_tasks.pop_front();

                        if (tm_item.cancelled && tm_item.cancelled->load(std::memory_order_acquire))
                            continue;

                        this->m_active_by_tid[std::this_thread::get_id()] = tm_item.ctid;
                    }

                    try
                    {
                        if (tm_item.fn && (!tm_item.cancelled || !tm_item.cancelled->load(std::memory_order_acquire)))
                            tm_item.fn();
                    }
                    catch (...)
                    {
                        {
                            std::lock_guard<std::mutex> tm_lock(this->m_mtx);
                            this->m_active_by_tid.erase(std::this_thread::get_id());
                        }
                        this->crashed();
                        return;
                    }

                    {
                        std::lock_guard<std::mutex> tm_lock(this->m_mtx);
                        this->m_active_by_tid.erase(std::this_thread::get_id());

                        auto it = this->m_cancel_flags.find(tm_item.ctid);
                        if (it != this->m_cancel_flags.end() && tm_item.cancelled)
                        {
                            std::erase(it->second, tm_item.cancelled);
                            if (it->second.empty())
                                this->m_cancel_flags.erase(it);
                        }
                    }
                }
            });
        }
    }

    /**
     * @brief ~ThreadPool
     *
     * Havuz sonlandirilirken tum worker'lari guvenli sekilde durdurur.
     */
    inline ThreadPool::~ThreadPool()
    {
        this->shutdown();
    }

    /**
     * @brief Is Running
     *
     * Havuzun durdurulmadigini ve core.crash uzerinde sinyal bulunmadigini dondurur.
     *
     * @return bool
     */
    [[nodiscard]] inline bool ThreadPool::is_running() const noexcept
    {
        return !this->m_stop.load(std::memory_order_acquire) && !CrashHandler::has_signal();
    }

    /**
     * @brief Get Thread Count
     *
     * Havuzdaki aktif worker thread sayisini dondurur.
     *
     * @return size_t
     */
    [[nodiscard]] inline std::size_t ThreadPool::get_thread_count() const noexcept
    {
        return this->m_workers.size();
    }

    /**
     * @brief Has Ctid
     *
     * Verilen ozel is ID'sinin (veya 0 ise genel islerin) kuyrukta/aktif islerde
     * bulunup bulunmadigini durum kodu olarak dondurur.
     *
     * @param ctid_t Control ID
     * @return LookupStatus
     */
    [[nodiscard]] inline LookupStatus ThreadPool::has_ctid(ctid_t arg_ctid) const noexcept
    {
        std::lock_guard<std::mutex> tm_lock(this->m_mtx);

        const auto check_present = [&](ctid_t id) -> bool {
            if (const auto it = this->m_cancel_flags.find(id); it != this->m_cancel_flags.end() && !it->second.empty())
                return true;
            for (const auto& [tid, active_ctid] : this->m_active_by_tid)
            {
                if (active_ctid == id)
                    return true;
            }
            return false;
        };

        if (arg_ctid == general_job_ctid)
            return check_present(general_job_ctid) ? LookupStatus::GeneralJobOnly : LookupStatus::NoGeneralJob;

        return check_present(arg_ctid) ? LookupStatus::Found : LookupStatus::NotFound;
    }

    /**
     * @brief Has Id
     *
     * Verilen thread ID'nin su an aktif calisan bir worker'a ait olup olmadigini dondurur.
     *
     * @param thread::id Thread ID
     * @return bool
     */
    [[nodiscard]] inline bool ThreadPool::has_id(std::thread::id arg_tid) const noexcept
    {
        std::lock_guard<std::mutex> tm_lock(this->m_mtx);
        return this->m_active_by_tid.contains(arg_tid);
    }

    /**
     * @brief Get Thread Ctid
     *
     * Verilen thread ID'nin o an yuruttugu isin ctid degerini dondurur; yoksa -1.
     *
     * @param thread::id Thread ID
     * @return ctid_t
     */
    [[nodiscard]] inline ctid_t ThreadPool::get_thread_ctid(std::thread::id arg_tid) const noexcept
    {
        std::lock_guard<std::mutex> tm_lock(this->m_mtx);
        const auto it = this->m_active_by_tid.find(arg_tid);
        return (it != this->m_active_by_tid.end()) ? it->second : -1;
    }

    /**
     * @brief Enqueue
     *
     * Yeni gorevi ctid etiketiyle kuyruga ekler ve bostaki worker'i uyandirir.
     *
     * @param function<void()> Function
     * @param ctid_t Control ID
     */
    inline void ThreadPool::enqueue(std::function<void()> arg_func, ctid_t arg_ctid) noexcept
    {
        if (!arg_func)
            return;

        auto flag = std::make_shared<std::atomic<bool>>(false);

        {
            std::lock_guard<std::mutex> tm_lock(this->m_mtx);
            if (this->m_stop.load(std::memory_order_acquire) || CrashHandler::has_signal())
                return;

            this->m_cancel_flags[arg_ctid].push_back(flag);
            this->m_tasks.push_back(TaskItem { arg_ctid, std::move(arg_func), std::move(flag) });
        }

        this->m_convar.notify_one();
    }

    /**
     * @brief Dequeue
     *
     * Belirtilen ctid'ye ait bekleyen gorevleri kuyruktan cikarir (genel is 0 dokunulmaz).
     *
     * @param ctid_t Control ID
     * @return bool
     */
    inline bool ThreadPool::dequeue(ctid_t arg_ctid) noexcept
    {
        if (arg_ctid == general_job_ctid)
            return false;

        std::lock_guard<std::mutex> tm_lock(this->m_mtx);
        const std::size_t before = this->m_tasks.size();

        std::erase_if(this->m_tasks, [arg_ctid](const TaskItem& item) {
            if (item.ctid == arg_ctid)
            {
                if (item.cancelled)
                    item.cancelled->store(true, std::memory_order_release);
                return true;
            }
            return false;
        });

        this->m_cancel_flags.erase(arg_ctid);
        return this->m_tasks.size() < before;
    }

    /**
     * @brief Shutdown
     *
     * Havuzu durdurur, bekleyen uyandirmalari yapar ve tum worker'lari join eder.
     */
    inline void ThreadPool::shutdown() noexcept
    {
        if (this->m_stop.exchange(true, std::memory_order_acq_rel))
            return;

        for (auto& worker : this->m_workers)
            worker.request_stop();

        this->m_convar.notify_all();

        const std::thread::id self_id = std::this_thread::get_id();
        for (auto& worker : this->m_workers)
        {
            if (worker.joinable() && worker.get_id() != self_id)
                worker.join();
        }
    }

    /**
     * @brief Stop
     *
     * Islem havuzunu durdurarak sonlandirir.
     */
    inline void ThreadPool::stop() noexcept
    {
        this->shutdown();
    }

    /**
     * @brief Stop By Thread IDs
     *
     * Verilen thread ID'lerin o an yuruttugu ozel isleri (ctid != 0) iptal eder.
     *
     * @param vector<thread::id>& Thread ID
     */
    inline void ThreadPool::stop(const std::vector<std::thread::id>& arg_tid) noexcept
    {
        std::unordered_set<std::thread::id> targets(arg_tid.begin(), arg_tid.end());
        std::vector<ctid_t> ctids_to_cancel;

        {
            std::lock_guard<std::mutex> tm_lock(this->m_mtx);
            for (const auto& [tid, ctid] : this->m_active_by_tid)
            {
                if (targets.contains(tid) && ctid != general_job_ctid)
                    ctids_to_cancel.push_back(ctid);
            }
        }

        for (ctid_t ctid : ctids_to_cancel)
            this->stop_by_ctid(ctid);
    }

    /**
     * @brief Stop By Ctid
     *
     * Belirtilen ozel is ID'sine ait isleri iptal/kuyruktan dusurur; ctid == 0 reddedilir.
     *
     * @param ctid_t Control ID
     * @return bool
     */
    inline bool ThreadPool::stop_by_ctid(ctid_t arg_ctid) noexcept
    {
        if (arg_ctid == general_job_ctid)
            return false;

        std::lock_guard<std::mutex> tm_lock(this->m_mtx);
        const auto it = this->m_cancel_flags.find(arg_ctid);
        if (it == this->m_cancel_flags.end())
            return false;

        for (const auto& flag : it->second)
        {
            if (flag)
                flag->store(true, std::memory_order_release);
        }

        std::erase_if(this->m_tasks, [arg_ctid](const TaskItem& item) {
            return item.ctid == arg_ctid;
        });

        this->m_cancel_flags.erase(it);
        return true;
    }

    /**
     * @brief Kill Thread
     *
     * Belirtilen ctid'ye ait isleri zorla/oncelikli iptal eder (genel is 0 korunur).
     *
     * @param ctid_t Control ID
     * @return bool
     */
    inline bool ThreadPool::kill_thread(ctid_t arg_ctid) noexcept
    {
        if (arg_ctid == general_job_ctid)
            return false;

        return this->stop_by_ctid(arg_ctid);
    }

    /**
     * @brief Crashed
     *
     * Beklenmedik istisna veya core.crash dispatch sirasinda havuzu guvenli sekilde sonlandirir.
     */
    inline void ThreadPool::crashed() noexcept
    {
        this->shutdown();
    }

    /**
     * @brief Apply Worker Affinity
     *
     * Verilen isci thread'in yerel tutamacini (native handle) hedef CPU cekirdegine
     * sabitler; desteklenmeyen platformlarda veya derleme bayraklarinda islem yapmaz.
     * 
     * @param jthread::native_handle_type Handle
     * @param size_t Core Index
     */
    inline void ThreadPool::apply_worker_affinity(
        [[maybe_unused]] std::jthread::native_handle_type arg_handle,
        [[maybe_unused]] std::size_t arg_core_idx) noexcept
    {
        #if defined(__linux__)
                cpu_set_t cpuset;
                CPU_ZERO(&cpuset);
                CPU_SET(arg_core_idx % CPU_SETSIZE, &cpuset);
                pthread_setaffinity_np(arg_handle, sizeof(cpu_set_t), &cpuset);
        #elif defined(_WIN32)
                constexpr std::size_t k_mask_bits = sizeof(DWORD_PTR) * 8ULL;
                const DWORD_PTR mask = static_cast<DWORD_PTR>(1ULL) << (arg_core_idx % k_mask_bits);
                const HANDLE thread_handle = reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(arg_handle));
                SetThreadAffinityMask(thread_handle, mask);
        #endif
    }
}