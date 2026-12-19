#include "colosseum/util/secret.h"
#include <atomic>
#include <cstring>
#include <utility>

namespace colosseum {

void secure_wipe(void* data, std::size_t size) noexcept {
    volatile unsigned char* p = static_cast<volatile unsigned char*>(data);
    while (size--) *p++ = 0;
    std::atomic_signal_fence(std::memory_order_seq_cst);
}

Secret::Secret(std::size_t capacity)
    : data_(new char[capacity + 1]()), capacity_(capacity) {}

Secret::~Secret() { clear(); }

Secret::Secret(Secret&& other) noexcept
    : data_(std::move(other.data_)),
      capacity_(std::exchange(other.capacity_, 0)),
      size_(std::exchange(other.size_, 0)) {}

bool Secret::push_back(char c) noexcept {
    if (size_ == capacity_) return false;
    data_[size_++] = c;
    data_[size_] = '\0';
    return true;
}

void Secret::pop_back() noexcept {
    if (size_ == 0) return;
    data_[--size_] = '\0';
}

void Secret::erase_front(std::size_t count) noexcept {
    if (count > size_) count = size_;
    std::memmove(data_.get(), data_.get() + count, size_ - count);
    secure_wipe(data_.get() + size_ - count, count);
    size_ -= count;
}

void Secret::clear() noexcept {
    if (data_) secure_wipe(data_.get(), capacity_ + 1);
    size_ = 0;
}

} // namespace colosseum
