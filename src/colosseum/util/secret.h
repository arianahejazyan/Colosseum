#pragma once

#include <cstddef>
#include <memory>
#include <string_view>

namespace colosseum {

// Overwrites memory in a way the compiler may not optimize away.
void secure_wipe(void* data, std::size_t size) noexcept;

// A fixed-capacity, null-terminated buffer for sensitive text such as tokens.
// It never reallocates, so no stray copies are left on the heap, it cannot be
// copied, and its memory is wiped when it is cleared or destroyed.
class Secret {
public:
    explicit Secret(std::size_t capacity);
    ~Secret();

    Secret(Secret&& other) noexcept;
    Secret(const Secret&) = delete;
    Secret& operator=(const Secret&) = delete;

    // Returns false, and changes nothing, when the buffer is full.
    bool push_back(char c) noexcept;
    void pop_back() noexcept;
    void erase_front(std::size_t count) noexcept;

    const char*      c_str() const noexcept { return data_.get(); }
    std::size_t      size() const noexcept { return size_; }
    bool             empty() const noexcept { return size_ == 0; }
    std::string_view view() const noexcept { return {data_.get(), size_}; }

private:
    void clear() noexcept;

    std::unique_ptr<char[]> data_;
    std::size_t capacity_ = 0;
    std::size_t size_ = 0;
};

} // namespace colosseum
