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
    // Signals
    inline constexpr std::uint32_t SigNone      = 0U;
    inline constexpr std::uint32_t SigSegFault  = 1U << 0;
    inline constexpr std::uint32_t SigAbort     = 1U << 1;
    inline constexpr std::uint32_t SigFloating  = 1U << 2;
    inline constexpr std::uint32_t SigIllegal   = 1U << 3;
    inline constexpr std::uint32_t SigTerminate = 1U << 4;
    inline constexpr std::uint32_t SigInterrupt = 1U << 5;

    // Signal Detection
    #ifndef __SIGNAL_DETECT__
        inline constexpr std::uint32_t kDefaultSignalMask = SigNone;
    #else
        inline constexpr std::uint32_t kDefaultSignalMask = static_cast<std::uint32_t>(__SIGNAL_DETECT__);
    #endif

    // Signal Entry
    struct SignalEntry
    {
        int sig_num;
        std::uint32_t mask_bit;
    };

    // Class
    class CrashHandler
    {
        private:
            static constexpr std::array<SignalEntry, 6> s_signal_map{{
                {SIGSEGV, SigSegFault},
                {SIGABRT, SigAbort},
                {SIGFPE,  SigFloating},
                {SIGILL,  SigIllegal},
                {SIGTERM, SigTerminate},
                {SIGINT,  SigInterrupt},
            }};

            static inline std::vector<CrashHandler*> s_instances{};
            static inline std::mutex s_list_mtx{};
            static inline std::once_flag s_init_flag{};
            static inline std::atomic<int> s_signal_code{0};
            static inline std::atomic<bool> s_signal_received{false};

            // Sinyal isleyicisi yalnızca async-signal-safe atomik yazma yapar.
            static void signal_handler(int arg_signal) noexcept;
            static void install_handlers() noexcept;
            static void register_instance(CrashHandler* arg_handler);
            static void unregister_instance(CrashHandler* arg_handler) noexcept;
            static void init();

        protected:
            CrashHandler();

            virtual void crashed() noexcept {}

        public:
            CrashHandler(const CrashHandler&) = delete;
            CrashHandler& operator=(const CrashHandler&) = delete;
            CrashHandler(CrashHandler&&) noexcept = delete;
            CrashHandler& operator=(CrashHandler&&) noexcept = delete;

            virtual ~CrashHandler();

            [[nodiscard]] static bool has_signal() noexcept;
            [[nodiscard]] static int get_signal() noexcept;

            static void clear_signal() noexcept;
            static void dispatch();
    };

    /**
     * @brief Crash Handler
     *
     * CrashHandler sınıfı, programın çökmesi durumunda özel işlevleri tetiklemek için bir temel sınıf sağlar.
     * Bu sınıf, sinyal işleyicilerini kurar ve çökme durumunda kayıtlı tüm CrashHandler örneklerini çağırır.
     */
    CrashHandler::CrashHandler()
    {
        init();
        register_instance(this);
    }

    /**
     * @brief ~Crash Handler
     *
     * CrashHandler sınıfının yıkıcısı, örneği kayıtlı örnekler listesinden kaldırır.
     * Bu, çökme durumunda artık çağrılmayacağı anlamına gelir.
     */
    CrashHandler::~CrashHandler()
    {
        unregister_instance(this);
    }

    /**
     * @brief Signal Handler
     *
     * Sinyal işleyicisi, belirli sinyalleri yakalar ve atomik olarak sinyal kodunu ve alınan sinyal durumunu günceller.
     * 
     * @param int Signal
     * @note Bu işlev yalnızca async-signal-safe işlevler çağırır ve sinyal işleyici bağlamında güvenlidir.
     *       Sinyal işleyici bağlamında, yalnızca atomik değişkenlere yazma yapılır ve diğer işlevler çağrılmaz.
     *       Bu, sinyal işleyici bağlamında güvenli bir şekilde sinyal kodunu ve alınan sinyal durumunu günceller.
     */
    void CrashHandler::signal_handler(int arg_signal) noexcept
    {
        s_signal_code.store(arg_signal, std::memory_order_release);
        s_signal_received.store(true, std::memory_order_release);
    }

    /**
     * @brief Install Handlers
     *
     * Sinyal işleyicilerini kurar ve belirli sinyalleri yakalamak için signal() işlevini kullanır.
     * Bu işlev, yalnızca bir kez çağrılır ve tüm CrashHandler örnekleri için geçerlidir.
     * Sinyal işleyicileri, belirli sinyalleri yakalar ve signal_handler() işlevini çağırır.
     */
    void CrashHandler::install_handlers() noexcept
    {
        for (const auto& entry : s_signal_map)
        {
            if ((kDefaultSignalMask & entry.mask_bit) != 0U)
            {
                (void)std::signal(entry.sig_num, signal_handler);
            }
        }
    }

    /**
     * @brief Register Instance
     *
     * CrashHandler örneğini kayıtlı örnekler listesine ekler.
     * 
     * @param CrashHandler* arg_handler
     * @note Bu işlev, bir CrashHandler örneğini kayıtlı örnekler
     *       listesine ekler ve çökme durumunda çağrılmasını sağlar.
     */
    void CrashHandler::register_instance(CrashHandler* arg_handler)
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

    /**
     * @brief Unregister Instance
     *
     * CrashHandler örneğini kayıtlı örnekler listesinden kaldırır.
     * 
     * @param CrashHandler* Handler
     *
     * @note Bu işlev, bir CrashHandler örneğini kayıtlı örnekler listesinden kaldırır ve çökme durumunda artık çağrılmayacağını sağlar.
     *       Bu, CrashHandler örneğinin ömrü sona erdiğinde veya artık çökme durumunda çağrılmasını istemediğinizde kullanılabilir.
     */
    void CrashHandler::unregister_instance(CrashHandler* arg_handler) noexcept
    {
        if (arg_handler == nullptr)
        {
            return;
        }

        std::scoped_lock tm_lock(s_list_mtx);
        std::erase(s_instances, arg_handler);
    }

    /**
     * @brief Init
     * 
     * CrashHandler sınıfını başlatır ve sinyal işleyicilerini kurar.
     * Bu işlev, yalnızca bir kez çağrılır ve tüm CrashHandler örnekleri için geçerlidir.
     * Sinyal işleyicileri, belirli sinyalleri yakalar ve signal_handler() işlevini çağırır.
     */
    void CrashHandler::init()
    {
        std::call_once(s_init_flag, install_handlers);
    }

    /**
     * @brief Has Signal
     * 
     * Çökme sinyali alınıp alınmadığını kontrol eder.
     * Bu işlev, sinyal işleyici bağlamında güvenli bir şekilde çağrılabilir ve sinyal kodunu kontrol etmek için kullanılabilir.
     *
     * @return bool
     */
    [[nodiscard]] bool CrashHandler::has_signal() noexcept
    {
        return s_signal_received.load(std::memory_order_acquire);
    }

    /**
     * @brief Get Signal
     * 
     * Çökme sinyalini alır.
     * Bu işlev, sinyal işleyici bağlamında güvenli bir şekilde çağrılabilir ve sinyal kodunu döndürmek için kullanılabilir.
     *
     * @return int 
     */
    [[nodiscard]] int CrashHandler::get_signal() noexcept
    {
        return s_signal_code.load(std::memory_order_acquire);
    }

    /**
     * @brief Clear Signal
     * 
     * Çökme sinyalini temizler.
     * Bu işlev, sinyal işleyici bağlamında güvenli bir şekilde çağrılabilir ve sinyal kodunu sıfırlamak için kullanılabilir.
     */
    void CrashHandler::clear_signal() noexcept
    {
        s_signal_received.store(false, std::memory_order_release);
        s_signal_code.store(0, std::memory_order_release);
    }

    /**
     * @brief Dispatch
     * 
     * Çökme sinyalini işler.
     * Bu işlev, sinyal işleyici bağlamında güvenli bir şekilde çağrılabilir ve çökme durumunda çalışan tüm CrashHandler örneklerini çağırır.
     */
    void CrashHandler::dispatch()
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
}