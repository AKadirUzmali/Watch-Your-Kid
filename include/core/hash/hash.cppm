// Abdulkadir U. - 2026/12/16
module;

// Include
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <typeinfo>
#include <vector>

// Module
export module core.hash;

// Namespace
export namespace core::hash
{
    // Class
    class Hash
    {
        public:
            Hash(const Hash&) = delete;
            Hash& operator=(const Hash&) = delete;

            Hash(Hash&&) noexcept = default;
            Hash& operator=(Hash&&) noexcept = default;

            virtual ~Hash() = default;

            virtual bool clean() noexcept = 0;
            virtual bool update(std::string_view arg_hash) noexcept = 0;

            [[nodiscard]] virtual bool compare(const Hash& arg_other) const noexcept = 0;
            [[nodiscard]] virtual std::string_view get() const noexcept = 0;

        protected:
            Hash() = default;

            virtual void mix(std::uint32_t arg_value) noexcept = 0;
    };
}