#pragma once

#include <tuple>
#include <type_traits>
#include <utility>
#include <functional>

#if defined(__GNUC__) || defined(__clang__)
#  define FN_UNUSED __attribute__((unused))
#else
#  define FN_UNUSED
#endif

namespace fn {

template <std::size_t N>
struct placeholder {};

inline constexpr placeholder<1> _1{};
inline constexpr placeholder<2> _2{};

namespace details {

template <class T>
using decay_t = std::decay_t<T>;

template <class T>
struct placeholder_index : std::integral_constant<int, 0> {};

template <std::size_t N>
struct placeholder_index<fn::placeholder<N>> : std::integral_constant<int, (int)N> {};

template <std::size_t I, typename... CallArgs>
auto get_call_arg(CallArgs&&... callArgs)
    -> decltype(std::get<I>(std::forward_as_tuple(std::forward<CallArgs>(callArgs)...)))
{
    return std::get<I>(std::forward_as_tuple(std::forward<CallArgs>(callArgs)...));
}

template <typename U>
U& unwrap(std::reference_wrapper<U> r) noexcept {
    return r.get();
}

template <typename T>
T&& unwrap(T&& v) noexcept {
    return std::forward<T>(v);
}

template <typename Bound, typename... CallArgs>
decltype(auto) resolve(Bound&& b, CallArgs&&... callArgs)
{
  constexpr int ph = placeholder_index<std::decay_t<Bound>>::value;

  if constexpr (ph > 0) {
    static_assert(ph <= (int)sizeof...(CallArgs), "placeholder not enough arguments");
    return get_call_arg<static_cast<std::size_t>(ph - 1)>(
        std::forward<CallArgs>(callArgs)...);
  } else {
    return unwrap(std::forward<Bound>(b));
  }
}

template <typename Fn, typename... Stored>
class binder {
private:
    template <typename Self, std::size_t... I, typename... CallArgs>
    static auto call_with_tuple(Self&& self, std::index_sequence<I...>, CallArgs&&... callArgs)
        -> decltype(std::forward<Self>(self).fn_(
            resolve(std::get<I>(std::forward<Self>(self).bound_),
                    std::forward<CallArgs>(callArgs)...)...));

    template <typename Self, typename... CallArgs>
    static auto call_impl(Self&& self, CallArgs&&... callArgs)
        -> decltype(binder<Fn, Stored...>::template call_with_tuple(
            std::forward<Self>(self),
            std::make_index_sequence<sizeof...(Stored)>(),
            std::forward<CallArgs>(callArgs)...));

public:
    template <typename F, typename... Args>
    explicit binder(F&& fn, Args&&... args)
        : fn_(std::forward<F>(fn))
        , bound_(Stored(std::forward<Args>(args))...)
    {
        static_assert(sizeof...(Args) == sizeof...(Stored), "bad bind arg count");
    }

    binder(const binder&) = default;
    binder& operator=(const binder&) = default;
    binder(binder&&) = default;
    binder& operator=(binder&&) = default;

    template <typename... CallArgs>
    auto operator()(CallArgs&&... callArgs) &
        -> decltype(call_impl(*this, std::forward<CallArgs>(callArgs)...))
    {
        return call_impl(*this, std::forward<CallArgs>(callArgs)...);
    }

    template <typename... CallArgs>
    auto operator()(CallArgs&&... callArgs) const &
        -> decltype(call_impl(*this, std::forward<CallArgs>(callArgs)...))
    {
        return call_impl(*this, std::forward<CallArgs>(callArgs)...);
    }

    template <typename... CallArgs>
    auto operator()(CallArgs&&... callArgs) &&
        -> decltype(call_impl(std::move(*this), std::forward<CallArgs>(callArgs)...))
    {
        return call_impl(std::move(*this), std::forward<CallArgs>(callArgs)...);
    }

private:
    Fn fn_;
    std::tuple<Stored...> bound_;
};


template <typename Fn, typename... Stored>
template <typename Self, typename... CallArgs>
auto binder<Fn, Stored...>::call_impl(Self&& self, CallArgs&&... callArgs)
    -> decltype(binder<Fn, Stored...>::template call_with_tuple(
        std::forward<Self>(self),
        std::make_index_sequence<sizeof...(Stored)>(),
        std::forward<CallArgs>(callArgs)...))
{
    return binder<Fn, Stored...>::template call_with_tuple(
        std::forward<Self>(self),
        std::make_index_sequence<sizeof...(Stored)>(),
        std::forward<CallArgs>(callArgs)...);
}

template <typename Fn, typename... Stored>
template <typename Self, std::size_t... I, typename... CallArgs>
auto binder<Fn, Stored...>::call_with_tuple(Self&& self, std::index_sequence<I...>, CallArgs&&... callArgs)
    -> decltype(std::forward<Self>(self).fn_(
        resolve(std::get<I>(std::forward<Self>(self).bound_),
                std::forward<CallArgs>(callArgs)...)...))
{
    return std::forward<Self>(self).fn_(
        resolve(std::get<I>(std::forward<Self>(self).bound_),
                std::forward<CallArgs>(callArgs)...)...);
}

} // namespace details

template <typename F, typename... BindArgs>
auto bind(F&& fn, BindArgs&&... bindArgs)
    -> details::binder<details::decay_t<F>, details::decay_t<BindArgs>...>
{
  using binder_t = details::binder<details::decay_t<F>, details::decay_t<BindArgs>...>;
  return binder_t(std::forward<F>(fn), std::forward<BindArgs>(bindArgs)...);
}

} // namespace fn
