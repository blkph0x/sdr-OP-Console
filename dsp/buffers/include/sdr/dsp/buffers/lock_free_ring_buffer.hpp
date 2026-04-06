#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

namespace sdr::dsp::buffers {

template <typename T>
class LockFreeRingBuffer {
public:
    explicit LockFreeRingBuffer(std::size_t capacity)
        : storage_(capacity + 1) {
        if (capacity == 0) {
            throw std::invalid_argument("ring buffer capacity must be greater than zero");
        }
    }

    [[nodiscard]] std::size_t capacity() const noexcept { return storage_.size() - 1; }

    [[nodiscard]] bool push(const T& value) noexcept {
        const auto head = head_.load(std::memory_order_relaxed);
        const auto next = increment(head);
        if (next == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        storage_[head] = value;
        head_.store(next, std::memory_order_release);
        return true;
    }

    [[nodiscard]] std::optional<T> pop() noexcept {
        const auto tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        T value = storage_[tail];
        tail_.store(increment(tail), std::memory_order_release);
        return value;
    }

    [[nodiscard]] std::size_t size() const noexcept {
        const auto head = head_.load(std::memory_order_acquire);
        const auto tail = tail_.load(std::memory_order_acquire);
        if (head >= tail) {
            return head - tail;
        }
        return storage_.size() - (tail - head);
    }

    [[nodiscard]] bool empty() const noexcept {
        return size() == 0;
    }

private:
    [[nodiscard]] std::size_t increment(std::size_t index) const noexcept {
        return (index + 1) % storage_.size();
    }

    std::vector<T> storage_;
    std::atomic<std::size_t> head_ {0};
    std::atomic<std::size_t> tail_ {0};
};

} // namespace sdr::dsp::buffers
