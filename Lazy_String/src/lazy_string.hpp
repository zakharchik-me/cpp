#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <algorithm>
#include <cctype>

namespace std_utils {

namespace details {

template <class CharT, class Traits>
struct buffer {
    std::size_t size = 0;
    std::unique_ptr<CharT[]> data;

    explicit buffer(std::size_t n) : size(n), data(new CharT[n + 1]) {
        Traits::assign(data[n], CharT{});
    }
};

template <class CharT, class Traits>
inline std::shared_ptr<buffer<CharT, Traits>> clone(const buffer<CharT, Traits>& src) {
    auto b = std::make_shared<buffer<CharT, Traits>>(src.size);
    if (src.size) Traits::copy(b->data.get(), src.data.get(), src.size);
    return b;
}

struct ci_char_traits : std::char_traits<char> {
    static unsigned char fold(unsigned char c) noexcept {
        return static_cast<unsigned char>(std::tolower(c));
    }

    static bool eq(char a, char b) noexcept {
        return fold(static_cast<unsigned char>(a)) == fold(static_cast<unsigned char>(b));
    }
    static bool lt(char a, char b) noexcept {
        return fold(static_cast<unsigned char>(a)) < fold(static_cast<unsigned char>(b));
    }
    static int compare(const char* s1, const char* s2, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) {
            const unsigned char a = fold(static_cast<unsigned char>(s1[i]));
            const unsigned char b = fold(static_cast<unsigned char>(s2[i]));
            if (a < b) return -1;
            if (a > b) return 1;
        }
        return 0;
    }
};

}

template <class CharT, class Traits = std::char_traits<CharT>>
class lazy_basic_string {
public:
    using traits_type     = Traits;
    using value_type      = CharT;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using pointer         = value_type*;
    using const_pointer   = const value_type*;
    using reference       = value_type&;
    using const_reference = const value_type&;

    static constexpr size_type npos = static_cast<size_type>(-1);

private:
    using buffer_type = details::buffer<CharT, Traits>;

    class char_proxy {
    public:
        char_proxy(lazy_basic_string& s, size_type i) noexcept : s_(&s), i_(i) {}

        operator value_type() const noexcept {
            return s_->buf_->data.get()[i_];
        }

        char_proxy& operator=(value_type ch) {
            s_->set_at(i_, ch);
            return *this;
        }

        char_proxy& operator=(const char_proxy& other) {
            return (*this = static_cast<value_type>(other));
        }

    private:
        lazy_basic_string* s_;
        size_type i_;
    };

    std::shared_ptr<buffer_type> buf_;

    static std::shared_ptr<buffer_type> empty_buf() {
        static std::shared_ptr<buffer_type> e = std::make_shared<buffer_type>(0);
        return e;
    }

    static int compare_raw(const_pointer a, size_type asz, const_pointer b, size_type bsz) {
        const size_type n = (std::min)(asz, bsz);
        const int r = (n == 0) ? 0 : Traits::compare(a, b, n);
        if (r != 0) return r;
        return (asz < bsz) ? -1 : (asz > bsz) ? 1 : 0;
    }

    void set_at(size_type pos, value_type ch) {
        const value_type cur = buf_->data.get()[pos];

        if (std::char_traits<value_type>::eq(cur, ch)) return;

        if (!buf_.unique()) {
            auto fresh = details::clone<CharT, Traits>(*buf_);
            buf_.swap(fresh);
        }
        Traits::assign(buf_->data.get()[pos], ch);
    }

    void append_raw(const_pointer s, size_type n) {
        if (n == 0) return;

        const size_type old = size();
        auto fresh = std::make_shared<buffer_type>(old + n);

        if (old) Traits::copy(fresh->data.get(), buf_->data.get(), old);
        Traits::copy(fresh->data.get() + old, s, n);
        buf_.swap(fresh);
    }

    void append_char(value_type ch) {
        const size_type old = size();
        auto fresh = std::make_shared<buffer_type>(old + 1);

        if (old) Traits::copy(fresh->data.get(), buf_->data.get(), old);
        Traits::assign(fresh->data.get()[old], ch);
        buf_.swap(fresh);
    }

public:
    lazy_basic_string() : buf_(empty_buf()) {}
    lazy_basic_string(const lazy_basic_string&) noexcept = default;
    lazy_basic_string& operator=(const lazy_basic_string&) noexcept = default;

    lazy_basic_string(const_pointer s) : buf_(empty_buf()) {
        if (!s) return;
        const size_type n = Traits::length(s);
        if (!n) return;

        auto fresh = std::make_shared<buffer_type>(n);
        Traits::copy(fresh->data.get(), s, n);
        buf_.swap(fresh);
    }

    lazy_basic_string(size_type count, value_type ch) : buf_(empty_buf()) {
        if (!count) return;
        auto fresh = std::make_shared<buffer_type>(count);
        Traits::assign(fresh->data.get(), count, ch);
        buf_.swap(fresh);
    }

    lazy_basic_string& operator=(const_pointer s) {
        lazy_basic_string tmp(s);
        swap(tmp);
        return *this;
    }

    lazy_basic_string& operator=(value_type ch) {
        lazy_basic_string tmp(1, ch);
        swap(tmp);
        return *this;
    }

    size_type size() const noexcept { return buf_->size; }
    bool empty() const noexcept { return size() == 0; }
    const_pointer c_str() const noexcept { return buf_->data.get(); }

    void clear() { buf_ = empty_buf(); }

    void swap(lazy_basic_string& other) noexcept { buf_.swap(other.buf_); }

    const_reference operator[](size_type pos) const noexcept {
        return buf_->data.get()[pos];
    }

    char_proxy operator[](size_type pos) noexcept {
        return char_proxy(*this, pos);
    }

    lazy_basic_string& operator+=(const lazy_basic_string& rhs) {
        append_raw(rhs.c_str(), rhs.size());
        return *this;
    }

    lazy_basic_string& operator+=(const_pointer rhs) {
        if (!rhs) return *this;
        append_raw(rhs, Traits::length(rhs));
        return *this;
    }

    lazy_basic_string& operator+=(value_type ch) {
        append_char(ch);
        return *this;
    }

    friend bool operator==(const lazy_basic_string& a, const lazy_basic_string& b) {
        if (a.size() != b.size()) return false;
        return compare_raw(a.c_str(), a.size(), b.c_str(), b.size()) == 0;
    }
    friend bool operator!=(const lazy_basic_string& a, const lazy_basic_string& b) { return !(a == b); }
    friend bool operator<(const lazy_basic_string& a, const lazy_basic_string& b) {
        return compare_raw(a.c_str(), a.size(), b.c_str(), b.size()) < 0;
    }

    friend bool operator==(const lazy_basic_string& a, const_pointer b) {
        const size_type bn = b ? Traits::length(b) : 0;
        if (a.size() != bn) return false;
        return compare_raw(a.c_str(), a.size(), b, bn) == 0;
    }
    friend bool operator==(const_pointer a, const lazy_basic_string& b) { return b == a; }
    friend bool operator!=(const lazy_basic_string& a, const_pointer b) { return !(a == b); }
    friend bool operator!=(const_pointer a, const lazy_basic_string& b) { return !(b == a); }

    friend bool operator<(const lazy_basic_string& a, const_pointer b) {
        const size_type bn = b ? Traits::length(b) : 0;
        return compare_raw(a.c_str(), a.size(), b, bn) < 0;
    }
    friend bool operator<(const_pointer a, const lazy_basic_string& b) {
        const size_type an = a ? Traits::length(a) : 0;
        return compare_raw(a, an, b.c_str(), b.size()) < 0;
    }

    friend lazy_basic_string operator+(lazy_basic_string lhs, const lazy_basic_string& rhs) { lhs += rhs; return lhs; }
    friend lazy_basic_string operator+(lazy_basic_string lhs, const_pointer rhs) { lhs += rhs; return lhs; }
    friend lazy_basic_string operator+(const_pointer lhs, const lazy_basic_string& rhs) { lazy_basic_string t(lhs); t += rhs; return t; }
    friend lazy_basic_string operator+(lazy_basic_string lhs, value_type rhs) { lhs += rhs; return lhs; }
    friend lazy_basic_string operator+(value_type lhs, const lazy_basic_string& rhs) { lazy_basic_string t(1, lhs); t += rhs; return t; }
};

template <class CharT, class Traits>
inline void swap(lazy_basic_string<CharT, Traits>& a, lazy_basic_string<CharT, Traits>& b) noexcept {
    a.swap(b);
}

using lazy_string  = lazy_basic_string<char>;
using lazy_wstring = lazy_basic_string<wchar_t>;
using lazy_istring = lazy_basic_string<char, details::ci_char_traits>;

} // namespace std_utils
