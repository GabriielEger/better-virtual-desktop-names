// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <utility>

namespace tv3events {
// Owner-thread-only invalidation coalescer. The transport must enqueue, never
// call Drain synchronously. Failed posts preserve the reason mask for retry.
// No timer, delegate, HWND, worker, or foreign-thread callback is owned here.
class DeferredEvents {
public:
    using Mask = std::uint32_t;
private:
    Mask pending_ = 0;
    bool posted_ = false, draining_ = false, stopped_ = false;
public:
    DeferredEvents() = default;
    DeferredEvents(const DeferredEvents&) = delete;
    DeferredEvents& operator=(const DeferredEvents&) = delete;
    template<class Post>
    bool Retry(Post&& post) noexcept {
        if (stopped_ || !pending_) return false;
        if (posted_ || draining_) return true;
        // Set first to avoid duplicate posts during reentrancy. A transport
        // that dispatches inline violates the contract; Drain rejects while
        // the call to Post is in progress.
        posted_ = true;
        posting_ = true;
        try { if (!std::forward<Post>(post)()) posted_ = false; }
        catch (...) { posted_ = false; }
        posting_ = false;
        return posted_;
    }
    template<class Post>
    bool Invalidate(Mask reasons, Post&& post) noexcept {
        if (stopped_ || !reasons) return false;
        pending_ |= reasons;
        return Retry(std::forward<Post>(post));
    }
    // The owner consumes a delivered message, not an arbitrary call to Drain.
    // Events raised during Update remain pending for one more deferred pass.
    // If Update throws, retain the original reasons for an explicit retry.
    template<class Update, class Post>
    bool Drain(Update&& update, Post&& post) noexcept {
        if (stopped_ || draining_ || posting_ || !posted_) return false;
        posted_ = false;
        auto reasons = std::exchange(pending_, 0);
        if (!reasons) return false;
        draining_ = true;
        bool ok = true;
        try { std::forward<Update>(update)(reasons); }
        catch (...) { ok = false; if (!stopped_) pending_ |= reasons; }
        draining_ = false;
        if (ok && pending_) Retry(std::forward<Post>(post));
        return ok;
    }
    // Stop deliberately does not pretend the OS removed a posted message.
    // Host must separately drain/destroy its transport before DLL unload.
    void Stop() noexcept { stopped_ = true; pending_ = 0; posted_ = false; }
    Mask Pending() const noexcept { return pending_; }
    bool Posted() const noexcept { return posted_; }
    bool Busy() const noexcept { return posting_ || draining_; }
    bool Stopped() const noexcept { return stopped_; }
private:
    bool posting_ = false;
};
} // namespace tv3events
