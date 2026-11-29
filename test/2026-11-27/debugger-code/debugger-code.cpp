// Abdulkadir U. - 2026/11/27

// Debugger
#define __DEBUGGER_T_DEV__

// #define __DEBUGGER_CSEL_20261127DEBUGGER 20261127
// #define __DEBUGGER_CSEL_CUSTOMCODE 202623421
// #define __DEBUGGER_CSEL_20261127FAKE 12345678

// Include
#include <iostream>
#include <format>
#include <string>
#include <cstdint>

#include <dev/debugger/debugger.hpp>

// Import
import core.time;
import core.sys.hardware.os;

// Namespace
namespace debug20261127
{
    inline constexpr std::size_t debugger = 20261127;
    inline constexpr std::size_t custom = 20261128;
    inline constexpr std::size_t fake = 12345678;
}

// Using Namespace
using namespace core;
using namespace core::sys::hardware;

// Main
int main()
{
    // test kodunu listeye ekle
    // DEBUGGER_ADD_CODE(__DEBUGGER_CSEL_20261127DEBUGGER, __DEBUGGER_CSEL_CUSTOMCODE);
    DEBUGGER_ADD_CODE(debug20261127::debugger, debug20261127::custom);

    // testi başlat
    // DEBUGGER(__DEBUGGER_CSEL_20261127DEBUGGER, std::cout << std::format("Arch: {}\n", os::get_name_arch()));
    DEBUGGER(debug20261127::debugger, std::cout << std::format("Arch: {}\n", os::get_name_arch()));

    // sahte kod testi
    // DEBUGGER(__DEBUGGER_CSEL_20261127FAKE, std::cout << std::format("Timestamp: {}\n", time::get_timestamp()));
    DEBUGGER(debug20261127::fake, std::cout << std::format("Timestamp: {}\n", time::get_timestamp()));

    // tekrar dene gerçek kod ile
    // DEBUGGER(__DEBUGGER_CSEL_CUSTOMCODE, std::cout << std::format("Timestamp: {}\n", time::get_timestamp()));
    DEBUGGER(debug20261127::custom, std::cout << std::format("Timestamp: {}\n", time::get_timestamp()));

    // hata ayıklayıcı kodunu silsin
    // DEBUGGER_DEL_CODE(__DEBUGGER_CSEL_20261127DEBUGGER, __DEBUGGER_CSEL_CUSTOMCODE);
    DEBUGGER_DEL_CODE(debug20261127::debugger, debug20261127::custom);

    // hepsini tekrarla farklı şekilde, çıktı vermeyecekler
    // DEBUGGER(__DEBUGGER_CSEL_20261127DEBUGGER, std::cout << std::format("Version: {}\n", os::get_version()));
    // DEBUGGER(__DEBUGGER_CSEL_20261127FAKE, std::cout << std::format("Date: {}\n", time::get_date()));
    // DEBUGGER(__DEBUGGER_CSEL_CUSTOMCODE, std::cout << std::format("Date: {}\n", time::get_date()));
    DEBUGGER(debug20261127::debugger, std::cout << std::format("Version: {}\n", os::get_version()));
    DEBUGGER(debug20261127::fake, std::cout << std::format("Date: {}\n", time::get_date()));
    DEBUGGER(debug20261127::custom, std::cout << std::format("Date: {}\n", time::get_date()));

    return 0;
}