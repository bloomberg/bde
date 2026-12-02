// bslmf_util.h                                                       -*-C++-*-
#ifndef INCLUDED_BSLMF_UTIL
#define INCLUDED_BSLMF_UTIL

#include <bsls_ident.h>
BSLS_IDENT("$Id: $")

//@PURPOSE: Provide low-level functions on `bslmf` types.
//
//@CLASSES:
//  bslmf::Util: utility class providing low-level functionality
//
//@DESCRIPTION: This component defines a utility `struct`, `bslmf::Util`, that
// serves as a namespace for a suite of functions that supply low-level
// functionality for implementing portable generic facilities such as might be
// found in the C++ standard library.
//
///`bslmf::Util::declval`
///----------------------
// The function `declval` emulates the C++ standard utility function
// `std::declval`.  It is declared but not defined, so may be named only in an
// unevaluated operand (such as with `sizeof` or, in C++11, with `decltype` or
// `noexcept`) where it produces an expression of the specified type without
// requiring that type to be constructible.  In C++11 and later, `declval<T>()`
// returns an rvalue reference to `T`, exactly as `std::declval<T>()` does; in
// C++03 and earlier it instead returns an lvalue reference to `T`, so
// `declval<T>()` is an lvalue.  In either case, the result is `T` itself for
// cv-`void`.
//
///`bslmf::Util::forward`
///----------------------
// The function `forward` emulates the C++ standard utility function
// `std::forward` with the addition that in C++03 a `bslmf::MovableRef<T>` is
// forwarded as a `bslmf::MovableRef<T>`.  This operation is typically used via
// `BSLS_COMPILERFEATURES_FORWARD` (along with
// `BSLS_COMPILERFEATURES_FORWARD_REF`) when forwarding arguments in a generic
// context.  See {Usage}.
//
///`bslmf::Util::forward_like`
///---------------------------
// The function `forward_like` emulates the C++23 standard utility function
// `std::forward_like`, which is typically used to forward a member (or other
// part) of an object with the value category and `const`-ness of that
// object.  `forward_like<M>(t)` returns a reference to `t` that is an lvalue
// if `M` is an lvalue reference and an rvalue otherwise, and that is
// `const`-qualified if either `t` or `M` is `const`-qualified; any `volatile`
// qualifier on `M` is ignored, while one on `t` is retained.  In C++03 and
// earlier, an rvalue result is returned as a `bslmf::MovableRef`.
//
///`bslmf::Util::forwardAsReference`
///---------------------------------
// The function `forwardAsReference`, like `forward`, emulates the C++ standard
// utility function `std::forward` with the difference that in C++03 a
// `bslmf::MovableRef<T>` is forwarded as `const T&` (instead of
// `bslmf::MovableRef<T>`).  This operation is intended to be used when
// forwarding a `MovableRef<T>` where that `MovableRef` is being supplied to a
// function that does not support `move` emulation, but will support true C++11
// rvalue references (e.g., `bdlf::BindUtil::bind`).
//
///`bslmf::Util::moveIfSupported`
///------------------------------
// The function `moveIfSupported` emulates the C++ standard utility function
// `std::move` with the addition that in C++03 an lvalue reference is returned
// instead.  This operation is intended to be used when moving an object to a
// function that does not support `move` emulation, but will support true C++11
// rvalue references (e.g., `bdlf::BindUtil::bind`).
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Using `bslmf::Util::forward`
///---------------------------------------
// Clients should generally not use `bslmf::Util::forward` directly; instead it
// should be used via `BSLS_COMPILERFEATURES_FORWARD` in conjunction with
// `BSLS_COMPILERFEATURES_FORWARD_REF`.  Here we show a simple factory type
// using `BSLS_COMPILERFEATURES_FORWARD`:
// ```
// template <class RESULT_TYPE>
// struct Factory {
//
//     template <class ARG_TYPE>
//     RESULT_TYPE create(BSLS_COMPILERFEATURES_FORWARD_REF(ARG_TYPE) arg) {
//         return RESULT_TYPE(BSLS_COMPILERFEATURES_FORWARD(ARG_TYPE, arg));
//     }
// };
// ```
// Notice that `bslmf::Util::forward` is only used in conjunction with
// `BSLS_COMPILERFEATURES_FORWARD_REF` because, in the example above, if the
// `create` function's parameter type were `ARG_TYPE&&` then it would be a
// C++11-only(!) forwarding reference, and we would simply use the standard
// `std::forward`.  Alternatively, if the parameter type were
// `MovableRef<ARG_TYPE>` then `arg` would *not* be a forwarding reference to
// be forwarded (certainly not in C++03).
//
///Example 2: Using `bslmf::Util::forwardAsReference`
///--------------------------------------------------
// Suppose we have a class `S` that has a copy constructor and, if compiling
// with C++11 or later, a move constructor.  We want to construct an `S` with
// the move constructor where it exists, and with the copy constructor
// otherwise.
//
// First we define `S` and a function, `doThat2`, that uses
// `bslmf::Util::forwardAsReference` to pass its `MovableRef<S>` argument to a
// function taking `S` by value:
// ```
// struct S {
//     S();
//     S(const S&);
// #if BSLS_COMPILERFEATURES_FULL_CPP11
//     S(S&&);
// #endif
// };
//
// S::S() {}
//
// S::S(const S&)
// {
//     printf("S copy c'tor\n");
// }
//
// #if BSLS_COMPILERFEATURES_FULL_CPP11
// S::S(S&&)
// {
//     printf("S move c'tor\n");
// }
// #endif
//
// void doThis2(S s)
// {
//     // ...
// }
//
// void doThat2(bslmf::MovableRef<S> value)
// {
//     doThis2(bslmf::Util::forwardAsReference<S>(value));
// }
// ```
// Then, in `main`, we pass an `S` object to `doThat2`:
// ```
// S s;
//
// doThat2(bslmf::MovableRefUtil::move(s));
// ```
// The output in C++03 is:
// ```
// S copy c'tor
// ```
// and in C++11 is:
// ```
// S move c'tor
// ```
//
///Example 3: Using `bslmf::Util::moveIfSupported`
///-----------------------------------------------
// Suppose we have a function, `doSomething`, that takes a non-`const` lvalue
// reference to the class `S` from Example 2 and, if compiling with C++11 or
// later, has an overload taking an rvalue reference.
//
// First we define `doSomething` and a function, `doSomethingElse`, that uses
// `bslmf::Util::moveIfSupported` to pass its by-value parameter to it:
// ```
// void doSomething(S&)
// {
//     printf("doSomething with an lvalue reference\n");
// }
//
// #if BSLS_COMPILERFEATURES_FULL_CPP11
// void doSomething(S&&)
// {
//     printf("doSomething with an rvalue reference\n");
// }
// #endif
//
// void doSomethingElse(S value)
// {
//     doSomething(bslmf::Util::moveIfSupported(value));
// }
// ```
// Then, in `main`, we pass an `S` object to `doSomethingElse`:
// ```
// S s;
//
// doSomethingElse(s);
// ```
// The output in C++03 is:
// ```
// S copy c'tor
// doSomething with an lvalue reference
// ```
// and in C++11 is:
// ```
// S copy c'tor
// doSomething with an rvalue reference
// ```

#include <bslscm_version.h>

#include <bslmf_addlvaluereference.h>
#include <bslmf_addrvaluereference.h>
#include <bslmf_enableif.h>
#include <bslmf_isconst.h>
#include <bslmf_islvaluereference.h>
#include <bslmf_movableref.h>
#include <bslmf_removereference.h>

#include <bsla_nodiscard.h>

#include <bsls_compilerfeatures.h>

#ifndef BDE_DONT_ALLOW_TRANSITIVE_INCLUDES
#include <bsls_cpp11.h>
#endif // BDE_DONT_ALLOW_TRANSITIVE_INCLUDES

namespace BloombergLP {

namespace bslmf {

                      // ===========
                      // struct Util
                      // ===========

/// This `struct` provides several functions that are specified in the
/// `<utility>` header of the C++ Standard, in order to support the `bsl`
/// library implementation without cycles into the native standard library,
/// and on platforms with only C++03 compilers available, where library
/// features may be emulated.
struct Util {

    // CLASS METHODS

    /// This function has no implementation.  It exists to allow for the
    /// appearance of a temporary object of the specified (template parameter)
    /// `t_TYPE` that can be used in unevaluated contexts.  Note that when
    /// using a C++03 compiler an lvalue reference (rather than an rvalue
    /// reference) to `t_TYPE` is returned.
#if BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_TYPE>
    static constexpr bsl::add_rvalue_reference_t<t_TYPE> declval() noexcept;
#else
    template <class t_TYPE>
    static typename bsl::add_lvalue_reference<t_TYPE>::type declval();
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

    /// Correctly forward the specified `t` argument based on the current
    /// compilation environment.
#if BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_TYPE>
    BSLA_NODISCARD static constexpr
    t_TYPE&& forward(bsl::remove_reference_t<t_TYPE>&  t) noexcept;
    template <class t_TYPE>
    BSLA_NODISCARD static constexpr
    t_TYPE&& forward(bsl::remove_reference_t<t_TYPE>&& t) noexcept;
#else
    template <class t_TYPE>
    BSLA_NODISCARD static
    const t_TYPE& forward(const t_TYPE&      t);
    template <class t_TYPE>
    BSLA_NODISCARD static
    MovableRef<t_TYPE> forward(MovableRef<t_TYPE> t);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

    /// Return an lvalue reference to the specified `t` if the (template
    /// parameter) `t_MODEL` is an lvalue reference; otherwise, return
    /// either an rvalue reference or a `bslmf::MovableRef` referring to
    /// `t`, depending on the current compilation environment.  The `const`
    /// type qualifier is added to the result referenced type if `t_MODEL`
    /// is a `const`-qualified type or reference thereof.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static constexpr
    const bsl::remove_reference_t<t_TYPE>& forward_like(t_TYPE&& t) noexcept
        requires bsl::is_lvalue_reference_v<t_MODEL>
              && bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>;
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static constexpr
    t_TYPE& forward_like(t_TYPE&& t) noexcept
        requires bsl::is_lvalue_reference_v<t_MODEL>
              && (!bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static constexpr
    const bsl::remove_reference_t<t_TYPE>&& forward_like(t_TYPE&& t) noexcept
        requires (!bsl::is_lvalue_reference_v<t_MODEL>)
              && bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>;
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static constexpr
    bsl::remove_reference_t<t_TYPE>&& forward_like(t_TYPE&& t) noexcept
        requires (!bsl::is_lvalue_reference_v<t_MODEL>)
              && (!bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>);
#elif BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_MODEL,
              class t_TYPE,
              bsl::enable_if_t<
                    bsl::is_lvalue_reference<t_MODEL>()
                 && bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
                 int> = 0>
    BSLA_NODISCARD static constexpr
    const bsl::remove_reference_t<t_TYPE>& forward_like(t_TYPE&& t) noexcept;
    template <class t_MODEL,
              class t_TYPE,
              bsl::enable_if_t<
                    bsl::is_lvalue_reference<t_MODEL>()
                 && !bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
                 int> = 0>
    BSLA_NODISCARD static constexpr
    t_TYPE& forward_like(t_TYPE&& t) noexcept;
    template <class t_MODEL,
              class t_TYPE,
              bsl::enable_if_t<
                    !bsl::is_lvalue_reference<t_MODEL>()
                 && bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
                 int> = 0>
    BSLA_NODISCARD static constexpr
    const bsl::remove_reference_t<t_TYPE>&& forward_like(t_TYPE&& t) noexcept;
    template <class t_MODEL,
              class t_TYPE,
              bsl::enable_if_t<
                    !bsl::is_lvalue_reference<t_MODEL>()
                 && !bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
                 int> = 0>
    BSLA_NODISCARD static constexpr
    bsl::remove_reference_t<t_TYPE>&& forward_like(t_TYPE&& t) noexcept;
#else
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    const t_TYPE& forward_like(
        bslmf::MovableRef<t_TYPE> t,
        typename bsl::enable_if<
            bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    const t_TYPE& forward_like(
        t_TYPE& t,
        typename bsl::enable_if<
            bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    t_TYPE& forward_like(
        bslmf::MovableRef<t_TYPE> t,
        typename bsl::enable_if<
            bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    t_TYPE& forward_like(
        t_TYPE& t,
        typename bsl::enable_if<
            bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    bslmf::MovableRef<const t_TYPE> forward_like(
        bslmf::MovableRef<t_TYPE> t,
        typename bsl::enable_if<
            !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    bslmf::MovableRef<const t_TYPE> forward_like(
        t_TYPE& t,
        typename bsl::enable_if<
            !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    bslmf::MovableRef<t_TYPE> forward_like(
        bslmf::MovableRef<t_TYPE> t,
        typename bsl::enable_if<
            !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
    template <class t_MODEL, class t_TYPE>
    BSLA_NODISCARD static
    bslmf::MovableRef<t_TYPE> forward_like(
        t_TYPE& t,
        typename bsl::enable_if<
            !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
            !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                          t_MODEL>::type>::value>::type * = 0);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

    /// Correctly forward the specified `t` argument as a reference type based
    /// on the current compilation environment.  Note that this function
    /// differs from `forward` in that when using a C++03 compiler,
    /// `MovableRef<T>` is forwarded as `const T&` (rather than
    /// `MovableRef<T>`), which is important when forwarding to a facility
    /// (e.g., `bdlf::BindUtil::bind`) which does not support
    /// `bslmf::MovableRef`.
#if BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_TYPE>
    BSLA_NODISCARD static constexpr
    t_TYPE&& forwardAsReference(bsl::remove_reference_t<t_TYPE>&  t) noexcept;
    template <class t_TYPE>
    BSLA_NODISCARD static constexpr
    t_TYPE&& forwardAsReference(bsl::remove_reference_t<t_TYPE>&& t) noexcept;
#else
    template <class t_TYPE>
    BSLA_NODISCARD static
    const t_TYPE& forwardAsReference(const t_TYPE&      t);
    template <class t_TYPE>
    BSLA_NODISCARD static
    const t_TYPE& forwardAsReference(MovableRef<t_TYPE> t);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

    /// Return an rvalue reference to the specified `t` argument.  If rvalue
    /// references are not supported, return an lvalue reference.
#if BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_TYPE>
    BSLA_NODISCARD static constexpr
    bsl::remove_reference_t<t_TYPE>&& moveIfSupported(t_TYPE&& t) noexcept;
#else
    template <class t_TYPE>
    BSLA_NODISCARD static
    typename bsl::remove_reference<t_TYPE>::type& moveIfSupported(t_TYPE& t);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11
};

// ============================================================================
//                        INLINE FUNCTION DEFINITIONS
// ============================================================================

                      // -----------
                      // struct Util
                      // -----------
// CLASS METHODS
#if BSLS_COMPILERFEATURES_FULL_CPP11
template <class t_TYPE>
constexpr
t_TYPE&& Util::forward(bsl::remove_reference_t<t_TYPE>&  t) noexcept
{
    return static_cast<t_TYPE&&>(t);
}

template <class t_TYPE>
constexpr
t_TYPE&& Util::forward(bsl::remove_reference_t<t_TYPE>&& t) noexcept
{
    return static_cast<t_TYPE&&>(t);
}

#else

template <class t_TYPE>
inline
const t_TYPE& Util::forward(const t_TYPE& t)
{
    return t;
}

template <class t_TYPE>
inline
bslmf::MovableRef<t_TYPE> Util::forward(bslmf::MovableRef<t_TYPE> t)
{
    return t;
}
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
template <class t_MODEL, class t_TYPE>
constexpr const bsl::remove_reference_t<t_TYPE>&
Util::forward_like(t_TYPE&& t) noexcept
    requires bsl::is_lvalue_reference_v<t_MODEL>
          && bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>
{
    return t;
}

template <class t_MODEL, class t_TYPE>
constexpr t_TYPE& Util::forward_like(t_TYPE&& t) noexcept
    requires bsl::is_lvalue_reference_v<t_MODEL>
          && (!bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>)
{
    return static_cast<t_TYPE&>(t);
}

template <class t_MODEL, class t_TYPE>
constexpr const bsl::remove_reference_t<t_TYPE>&&
Util::forward_like(t_TYPE&& t) noexcept
    requires (!bsl::is_lvalue_reference_v<t_MODEL>)
          && bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>
{
    return static_cast<bsl::remove_reference_t<t_TYPE>&&>(t);
}

template <class t_MODEL, class t_TYPE>
constexpr bsl::remove_reference_t<t_TYPE>&&
Util::forward_like(t_TYPE&& t) noexcept
    requires (!bsl::is_lvalue_reference_v<t_MODEL>)
          && (!bsl::is_const_v<bsl::remove_reference_t<t_MODEL>>)
{
    return static_cast<bsl::remove_reference_t<t_TYPE>&&>(t);
}
#elif BSLS_COMPILERFEATURES_FULL_CPP11
template <class t_MODEL,
          class t_TYPE,
          bsl::enable_if_t<
                bsl::is_lvalue_reference<t_MODEL>()
             && bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
             int> >
constexpr const bsl::remove_reference_t<t_TYPE>&
Util::forward_like(t_TYPE&& t) noexcept
{
    return t;
}

template <class t_MODEL,
          class t_TYPE,
          bsl::enable_if_t<
                bsl::is_lvalue_reference<t_MODEL>()
             && !bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
             int> >
constexpr t_TYPE& Util::forward_like(t_TYPE&& t) noexcept
{
    return static_cast<t_TYPE&>(t);
}

template <class t_MODEL,
          class t_TYPE,
          bsl::enable_if_t<
                !bsl::is_lvalue_reference<t_MODEL>()
             && bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
             int> >
constexpr const bsl::remove_reference_t<t_TYPE>&&
Util::forward_like(t_TYPE&& t) noexcept
{
    return static_cast<bsl::remove_reference_t<t_TYPE>&&>(t);
}

template <class t_MODEL,
          class t_TYPE,
          bsl::enable_if_t<
                !bsl::is_lvalue_reference<t_MODEL>()
             && !bsl::is_const<bsl::remove_reference_t<t_MODEL>>(),
             int> >
constexpr bsl::remove_reference_t<t_TYPE>&&
Util::forward_like(t_TYPE&& t) noexcept
{
    return static_cast<bsl::remove_reference_t<t_TYPE>&&>(t);
}
#else
template <class t_MODEL, class t_TYPE>
inline const t_TYPE& Util::forward_like(
    bslmf::MovableRef<t_TYPE> t,
    typename bsl::enable_if<
        bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return static_cast<const t_TYPE&>(t);
}

template <class t_MODEL, class t_TYPE>
inline const t_TYPE& Util::forward_like(
    t_TYPE& t,
    typename bsl::enable_if<
        bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return static_cast<const t_TYPE&>(t);
}

template <class t_MODEL, class t_TYPE>
inline t_TYPE& Util::forward_like(
    bslmf::MovableRef<t_TYPE> t,
    typename bsl::enable_if<
        bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return static_cast<t_TYPE&>(t);
}

template <class t_MODEL, class t_TYPE>
inline t_TYPE& Util::forward_like(
    t_TYPE& t,
    typename bsl::enable_if<
        bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return t;
}

template <class t_MODEL, class t_TYPE>
inline bslmf::MovableRef<const t_TYPE> Util::forward_like(
    bslmf::MovableRef<t_TYPE> t,
    typename bsl::enable_if<
        !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return bslmf::MovableRefUtil::move(static_cast<const t_TYPE&>(t));
}

template <class t_MODEL, class t_TYPE>
inline bslmf::MovableRef<const t_TYPE> Util::forward_like(
    t_TYPE& t,
    typename bsl::enable_if<
        !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return bslmf::MovableRefUtil::move(static_cast<const t_TYPE&>(t));
}

template <class t_MODEL, class t_TYPE>
inline bslmf::MovableRef<t_TYPE> Util::forward_like(
    bslmf::MovableRef<t_TYPE> t,
    typename bsl::enable_if<
        !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        !bsl::is_const<
            typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return t;
}

template <class t_MODEL, class t_TYPE>
inline bslmf::MovableRef<t_TYPE> Util::forward_like(
    t_TYPE& t,
    typename bsl::enable_if<
        !bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value &&
        !bsl::is_const<typename bslmf::MovableRefUtil::RemoveReference<
                                              t_MODEL>::type>::value>::type *)
{
    return bslmf::MovableRefUtil::move(t);
}
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#if BSLS_COMPILERFEATURES_FULL_CPP11
template <class t_TYPE>
constexpr
t_TYPE&& Util::forwardAsReference(bsl::remove_reference_t<t_TYPE>&  t) noexcept
{
    return static_cast<t_TYPE&&>(t);
}

template <class t_TYPE>
constexpr
t_TYPE&& Util::forwardAsReference(bsl::remove_reference_t<t_TYPE>&& t) noexcept
{
    return static_cast<t_TYPE&&>(t);
}

#else

template <class t_TYPE>
inline
const t_TYPE& Util::forwardAsReference(const t_TYPE& t)
{
    return t;
}

template <class t_TYPE>
inline
const t_TYPE& Util::forwardAsReference(bslmf::MovableRef<t_TYPE> t)
{
    return bslmf::MovableRefUtil::access(t);
}
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#if BSLS_COMPILERFEATURES_FULL_CPP11
template <class t_TYPE>
constexpr
bsl::remove_reference_t<t_TYPE>&& Util::moveIfSupported(t_TYPE&& t) noexcept
{
    return static_cast<bsl::remove_reference_t<t_TYPE>&&>(t);
}

#else

template <class t_TYPE>
inline
typename bsl::remove_reference<t_TYPE>::type& Util::moveIfSupported(t_TYPE& t)
{
    return static_cast<typename bsl::remove_reference<t_TYPE>::type&>(t);
}
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

}  // close package namespace
}  // close enterprise namespace

#endif

// ----------------------------------------------------------------------------
// Copyright 2016 Bloomberg Finance L.P.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
// ----------------------------- END-OF-FILE ----------------------------------
