#pragma once
/**
 * ctopo — Pimpl RAII wrapper
 * Part of ctopo::v1::detail
 * Per D-03: simplifies the common pattern of unique_ptr<Impl>
 */

#include <memory>

namespace ctopo::v1::detail {

    // Pimpl RAII wrapper — simplifies the common pattern of unique_ptr<Impl>
    // Used by all externally-visible classes per D-03
    template<typename Impl>
    class pimpl {
    public:
        template<typename... Args>
        explicit pimpl(Args&&... args)
            : pImpl_(std::make_unique<Impl>(std::forward<Args>(args)...)) {}

        // Copyable if Impl is copyable
        pimpl(const pimpl& other) : pImpl_(std::make_unique<Impl>(*other.pImpl_)) {}
        pimpl& operator=(const pimpl& other) { pImpl_ = std::make_unique<Impl>(*other.pImpl_); return *this; }

        // Moveable
        pimpl(pimpl&&) = default;
        pimpl& operator=(pimpl&&) = default;

        ~pimpl() = default;

        Impl* operator->() { return pImpl_.get(); }
        const Impl* operator->() const { return pImpl_.get(); }
        Impl& operator*() { return *pImpl_; }
        const Impl& operator*() const { return *pImpl_; }

    private:
        std::unique_ptr<Impl> pImpl_;
    };

} // namespace ctopo::v1::detail
