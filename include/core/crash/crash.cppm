// Abdulkadir U. - 2026/11/29
module;

// Include
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <csignal>
#include <mutex>
#include <vector>

// Module
export module core.crash;

// Namespace
export namespace core::crash
{
    inline constexpr std::uint32_t SigNone      = 0U;
    inline constexpr std::uint32_t SigSegFault  = 1U << 0;
    inline constexpr std::uint32_t SigAbort     = 1U << 1;
    inline constexpr std::uint32_t SigFloating  = 1U << 2;
    inline constexpr std::uint32_t SigIllegal   = 1U << 3;
    inline constexpr std::uint32_t SigTerminate = 1U << 4;
    inline constexpr std::uint32_t SigInterrupt = 1U << 5;

#ifndef __SIGNAL_DETECT__
    inline constexpr std::uint32_t kDefaultSignalMask = SigNone;
#else
    inline constexpr std::uint32_t kDefaultSignalMask = static_cast<std::uint32_t>(__SIGNAL_DETECT__);
#endif

    class CrashHandler
    {
    private:
        static constexpr std::array<int, 6> s_signals{
            SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGTERM, SIGINT
        };

        static inline std::vector<CrashHandler*> s_instances{};
        static inline std::mutex s_list_mtx{};
        static inline std::once_flag s_init_flag{};
        static inline std::atomic<int> s_signal_code{0};

        static void install_handlers() noexcept
        {
            static_assert(s_signals.size() <= 32, "Sinyal maskesi 32 bit sinirini asmamali.");

            for (std::size_t tm_idx = 0; tm_idx < s_signals.size(); ++tm_idx)
            {
                if ((kDefaultSignalMask & (1U << tm_idx)) != 0U)
                {
                    std::signal(s_signals[tm_idx], signal_handler);
                }
            }
        }

        static void register_instance(CrashHandler* arg_handler)
        {
            if (arg_handler == nullptr)
            {
                return;
            }

            std::scoped_lock tm_lock(s_list_mtx);
            if (std::ranges::find(s_instances, arg_handler) == s_instances.end())
            {
                s_instances.push_back(arg_handler);
            }
        }

        static void unregister_instance(CrashHandler* arg_handler)
        {
            if (arg_handler == nullptr)
            {
                return;
            }

            std::scoped_lock tm_lock(s_list_mtx);
            std::erase(s_instances, arg_handler);
        }

        static void signal_handler(int arg_signal) noexcept
        {
            s_signal_code.store(arg_signal, std::memory_order_release);
            dispatch();
        }

        static void init()
        {
            std::call_once(s_init_flag, install_handlers);
        }

    protected:
        CrashHandler()
        {
            register_instance(this);
            init();
        }

        virtual void crashed() noexcept {}

    public:
        CrashHandler(const CrashHandler&) = delete;
        CrashHandler& operator=(const CrashHandler&) = delete;
        CrashHandler(CrashHandler&&) noexcept = delete;
        CrashHandler& operator=(CrashHandler&&) noexcept = delete;

        virtual ~CrashHandler()
        {
            unregister_instance(this);
        }

        [[nodiscard]] static bool has_signal() noexcept
        {
            return s_signal_code.load(std::memory_order_acquire) != 0;
        }

        [[nodiscard]] static int get_signal() noexcept
        {
            return s_signal_code.load(std::memory_order_acquire);
        }

        static void dispatch()
        {
            if (!has_signal())
            {
                return;
            }

            std::vector<CrashHandler*> tm_snapshot;
            {
                std::scoped_lock tm_lock(s_list_mtx);
                tm_snapshot = s_instances;
            }

            for (CrashHandler* tm_handler : tm_snapshot)
            {
                if (tm_handler != nullptr)
                {
                    tm_handler->crashed();
                }
            }
        }
    };
}