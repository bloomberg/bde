// bslstl_unexpected.h                                                -*-C++-*-

#ifndef INCLUDED_BSLSTL_UNEXPECTED
#define INCLUDED_BSLSTL_UNEXPECTED

#include <bsls_ident.h>
BSLS_IDENT("$Id: $")

//@PURPOSE: Provide an allocator-aware standard-compliant `unexpected` type.
//
//@CLASSES:
//  bsl::unexpected: allocator-aware implementation of `std::unexpected`
//  bsl::unexpect_t: provides the `bsl::unexpect` construction tag
//
//@CANONICAL_HEADER: bsl_expected.h
//
//@SEE_ALSO: bslstl_expected, bslstl_badexpectedaccess
//
//@DESCRIPTION: This component provides `bsl::unexpected`, an allocator-aware
// implementation of the standard `std::unexpected`.  It wraps an error value
// so that nothing mistakes it for a valid one.  Its job is to put a
// `bsl::expected` into the error state: a `bsl::unexpected<t_ERROR_TYPE>`
// converts implicitly to any `bsl::expected` whose error type is implicitly
// convertible from `t_ERROR_TYPE`, so a function returning a `bsl::expected`
// can `return bsl::unexpected<E>(...)`.  When the error type is only
// explicitly constructible from `t_ERROR_TYPE`, the conversion is explicit.
//
// This component also provides `bsl::unexpect_t` and the `bsl::unexpect`
// object of that type, the tag that selects the `bsl::expected` constructors
// which build the contained error in place.
//
// `t_ERROR_TYPE` must be a non-array object type.  It may not be a
// specialization of `bsl::unexpected`, nor cv-qualified, nor a reference, nor
// a function.  `bsl::unexpected` is allocator-aware exactly when
// `t_ERROR_TYPE` is, and then every constructor has an allocator-extended
// counterpart.
//
///Differences from (C++26) Standard
///---------------------------------
// | Feature                | Standard            | BDE Implementation        |
// | :--------------------- | :------------------ | :------------------------ |
// | Allocator-awareness    | Not allocator-aware | Yes, if t_ERROR_... is AA |
// | allocator_type typedef | Not present         | Yes, if t_ERROR_... is AA |
// | get_allocator() method | Not present         | Yes, if t_ERROR_... is AA |
// | Alloc-extended ctors   | Not present         | Yes, (bsl::allocator<>)   |
// | Move ctor allocator    | n/a                 | Propagated from the src   |
// | Copy ctor allocator    | n/a                 | The default allocator     |
// | constexpr              | All constexpr       | Only when not AA (1)      |
// | Cond. triv. copy/move  | Yes                 | Never trivial (3)         |
// | Constrained ctors      | Yes                 | Only in C++20 (4)         |
// | Language level         | C++23               | C++03 onwards (2)         |
//
// 1. The allocator-aware specialization stores its error in a
//    `bslalg::ConstructorProxy`, which is not a literal type, so only a
//    non-allocator-aware `bsl::unexpected` can be used in a constant
//    expression.
// 2. The standard states the constraints in terms of `is_constructible` and
//    the `is_nothrow_*` traits, which `bsl` does not provide in C++03.  A
//    constraint that cannot be expressed goes unenforced, so a misuse is a
//    hard error inside the implementation rather than a clean
//    overload-resolution failure.  `bslstl_optional` makes the same
//    tradeoff.
// 3. The copy and move constructors are specified as `= default`, and so are
//    conditionally trivial.  This implementation declares them, so they are
//    never trivial.  Conditional triviality could come from a P0848
//    `requires` clause in C++20, or from a storage layer whose special
//    members are defaulted; this implementation uses neither.
// 4. The copy and move operations, and the in-place constructors, are
//    constrained on the error type only in C++20, by `requires` clauses.
//    Before C++20 they are declared unconditionally, so a trait such as
//    `std::is_copy_constructible` may answer `true` for an operation that
//    fails to compile.  See {bslstl_expected}'s {Pre-C++20 Differences}.
//
///Language Level
///--------------
// This component works in every language mode BDE supports, down to C++03.  A
// pre-C++11 build differs in three ways:
//
// * Two of the four `error` overloads are missing.  Ref-qualifiers arrived in
//   C++11, so the rvalue-qualified pair cannot be declared, and `error()` on
//   an rvalue returns an lvalue reference.  `bsl::optional::value` makes the
//   same tradeoff.
//
// * The constructors that take a forwarding reference instead accept
//   `const T&` and `bslmf::MovableRef<T>`, which approximates a forwarding
//   reference as closely as C++03 allows.  An argument passed through
//   `bslmf::MovableRefUtil::move` is moved, as in C++11, but a temporary is
//   copied where C++11 would move it.
//
// * `sim_cpp11_features` replaces the variadic in-place constructors with
//   fixed-arity overloads, in the generated `bslstl_unexpected_cpp03`, up to
//   `BSLSTL_UNEXPECTED_VARIADIC_LIMIT` (10) arguments.  That component comes
//   from this one and is never edited by hand.
//
// Nothing else changes.  `constexpr`, `noexcept`, initializer lists, and CTAD
// each hang off their own `BSLS_COMPILERFEATURES_SUPPORT_*` macro and degrade
// where the language lacks them.
//
// Each of the three is a restriction, so C++03 code keeps working when the
// same source is compiled as C++11 or newer.  The exceptions are the
// reference type `error()` returns for an rvalue object, how many copies and
// moves an operation makes, what a type trait answers, and whether a misuse
// is a substitution failure or a hard error (see {bslstl_expected}'s
// {Pre-C++20 Differences} section).
//
// In every language mode, `bsl::unexpected` names this class template.  The
// `bsl` headers no longer bring the C++98 function `std::unexpected` (removed
// in C++17) into namespace `bsl`, since the two names cannot coexist there.
// Code that called `bsl::unexpected()` must call `std::unexpected()` instead,
// where the standard library still provides it.  `bsl::unexpected_handler`,
// `bsl::set_unexpected`, and `bsl::get_unexpected` are unchanged.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Tagging a returned error value
///- - - - - - - - - - - - - - - - - - - - -
// Suppose we are writing a type that holds either a result or an error, and
// both have the same type -- here, `int`.  A constructor taking an `int`
// cannot tell them apart, so the error path takes a `bsl::unexpected<int>`
// instead: the wrapper is what distinguishes the error.  This is how
// `bsl::expected` uses this component.  First, we define the type:
// ```
// class IntResult {
//
//     // DATA
//     int  d_data;      // the result, or the error code
//     bool d_isError;   // `true` if `d_data` is an error code
//
//   public:
//     // CREATORS
//
//     /// Create an `IntResult` holding the specified `value`.
//     IntResult(int value)                                       // IMPLICIT
//     : d_data(value)
//     , d_isError(false)
//     {
//     }
//
//     /// Create an `IntResult` holding the error code carried by the
//     /// specified `error`.
//     IntResult(const bsl::unexpected<int>& error)               // IMPLICIT
//     : d_data(error.error())
//     , d_isError(true)
//     {
//     }
//
//     // ACCESSORS
//
//     /// Return `true` if this object holds an error code.
//     bool isError() const { return d_isError; }
//
//     /// Return the held result or error code.
//     int data() const { return d_data; }
// };
// ```
// Then, we write a function that returns one or the other.  Note that the
// success path needs no wrapper, and that the `unexpected` object on the
// failure path converts implicitly to the return type:
// ```
// IntResult divide(int dividend, int divisor)
// {
//     if (0 == divisor) {
//         return bsl::unexpected<int>(EDOM); // from <errno.h>
//     }
//     return dividend / divisor;
// }
// ```
// Next, we call it and inspect the results:
// ```
// void example1()
// {
//     IntResult good = divide(10, 2);
//     assert(!good.isError());
//     assert(5 == good.data());
//
//     IntResult bad = divide(10, 0);
//     assert(bad.isError());
//     assert(EDOM == bad.data());
// }
// ```
// Finally, note that an `unexpected` object can also be compared, swapped,
// and -- when its error type is allocator-aware -- constructed with an
// explicit allocator:
// ```
// void example2(bslma::Allocator *basicAllocator)
// {
//     bsl::unexpected<bsl::string> a(bsl::allocator_arg,
//                                    basicAllocator,
//                                    "disk full");
//     assert("disk full" == a.error());
//     assert(basicAllocator == a.get_allocator().mechanism());
//
//     bsl::unexpected<bsl::string> b(a);
//     assert(a == b);
// }
// ```

#include <bslscm_version.h>

#include <bslstl_inplace.h>

#include <bsla_nodiscard.h>

#include <bslalg_constructorproxy.h>

#include <bslma_aatypeutil.h>
#include <bslma_bslallocator.h>
#include <bslma_usesbslmaallocator.h>

#include <bslmf_allocatorargt.h>
#include <bslmf_assert.h>
#include <bslmf_isconvertible.h>
#include <bslmf_iscopyconstructible.h>
#include <bslmf_isnothrowmoveconstructible.h>
#include <bslmf_isnothrowswappable.h>
#include <bslmf_isswappable.h>
#include <bslmf_movableref.h>
#include <bslmf_removecvref.h>
#include <bslmf_usesallocatorargt.h>
#include <bslmf_voidtype.h>

#include <bsls_compilerfeatures.h>
#include <bsls_keyword.h>
#include <bsls_libraryfeatures.h>

#include <utility>  // `std::declval`, `std::swap`

#ifndef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
// `std::swap` lived in `<algorithm>` before C++11 moved it to `<utility>`.
#include <algorithm>  // `std::swap`
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP23_BASELINE_LIBRARY
#include <expected>  // `unexpect_t`
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#include <initializer_list>
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
#include <type_traits>
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

#if BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
// clang-format off
// Include version that can be compiled with C++03
// Generated on Mon Sep 14 14:01:25 2026
// Command line: sim_cpp11_features bslstl_unexpected.h

# define COMPILING_BSLSTL_UNEXPECTED_H
# include <bslstl_unexpected_cpp03.h>
# undef COMPILING_BSLSTL_UNEXPECTED_H

// clang-format on
#else

// ============================================================================
//                     `BSLSTL_UNEXPECTED_*` Macros
// ============================================================================

// [expected] states the constraints on `bsl::unexpected` in terms of the
// C++11 type traits `is_constructible`, `is_assignable`, and the
// `is_nothrow_*` family.  Those traits cannot be implemented without compiler
// support and `bsl` does not provide them in a C++03 build, so -- exactly as
// `bslstl_optional` does -- each is wrapped in a macro that yields the trait
// in C++11 and later and a caller-supplied `DEFAULT` (almost always `true`,
// i.e. "constraint not enforced") in C++03.  A C++03 misuse therefore
// produces a hard error inside the implementation rather than a clean
// overload-resolution failure.
//
// Note that the traits that `bsl` *does* provide in C++03 are used directly,
// spelled with `::value` rather than the `_v` variable templates, which are
// themselves a C++14 feature.

// The following macros are component-private, so it is an error for any of
// them to be defined before this header defines them.

#ifdef BSLSTL_UNEXPECTED_ACCESS
#error BSLSTL_UNEXPECTED_ACCESS is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG
#error BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_NOTHROW_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_NOTHROW_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_ASSIGNABLE
#error BSLSTL_UNEXPECTED_IS_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_DEFAULT_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_DEFAULT_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_MOVE_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_COPY_ASSIGNABLE
#error BSLSTL_UNEXPECTED_IS_COPY_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_MOVE_ASSIGNABLE
#error BSLSTL_UNEXPECTED_IS_MOVE_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE
#error BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_TRIVIALLY_DESTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_TRIVIALLY_DESTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_SWAPPABLE
#error BSLSTL_UNEXPECTED_IS_SWAPPABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE
#error BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_SAME
#error BSLSTL_UNEXPECTED_IS_SAME is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_VOID
#error BSLSTL_UNEXPECTED_IS_VOID is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_COPY_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_COPY_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE
#error BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef UNEXPECTED_USES_BSLMA
#error UNEXPECTED_USES_BSLMA is already defined!
#endif

// `bslmf::MovableRefUtil::access` is not itself `constexpr`, so a move
// operation that called it could not be used in a constant expression.  In
// C++11 and later a `MovableRef<T>` *is* a `T&&` and no accessor is needed, so
// this macro elides the call there and the move operations stay `constexpr`.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
#define BSLSTL_UNEXPECTED_ACCESS(X) (X)
#else
#define BSLSTL_UNEXPECTED_ACCESS(X)                                           \
    BloombergLP::bslmf::MovableRefUtil::access(X)
#endif

// C++03 does not allow a default template argument on a *function* template.
// [expected] gives the value constructors below `class Err = E`, but `Err` is
// always deduced from the argument, so the default is never used and dropping
// it in C++03 costs nothing.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DEFAULT_TEMPLATE_ARGS
#define BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG(ARG) = ARG
#else
#define BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG(ARG)
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

#define BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(U, V, DEFAULT)                     \
    (std::is_constructible<U, V>::value)

#define BSLSTL_UNEXPECTED_IS_NOTHROW_CONSTRUCTIBLE(U, V, DEFAULT)             \
    (std::is_nothrow_constructible<U, V>::value)

#define BSLSTL_UNEXPECTED_IS_ASSIGNABLE(U, V, DEFAULT)                        \
    (std::is_assignable<U, V>::value)

#define BSLSTL_UNEXPECTED_IS_DEFAULT_CONSTRUCTIBLE(U, DEFAULT)                \
    (std::is_default_constructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_MOVE_CONSTRUCTIBLE(U, DEFAULT)                   \
    (std::is_move_constructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_COPY_ASSIGNABLE(U, DEFAULT)                      \
    (std::is_copy_assignable<U>::value)

#define BSLSTL_UNEXPECTED_IS_MOVE_ASSIGNABLE(U, DEFAULT)                      \
    (std::is_move_assignable<U>::value)

#define BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(U, DEFAULT)              \
    (std::is_nothrow_move_assignable<U>::value)

#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(U, DEFAULT)         \
    (std::is_trivially_copy_constructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(U, DEFAULT)         \
    (std::is_trivially_move_constructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(U, DEFAULT)               \
    (std::is_trivially_destructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_SWAPPABLE(U, DEFAULT)                            \
    (bsl::is_swappable<U>::value)

#define BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE(U, DEFAULT)                    \
    (bsl::is_nothrow_swappable<U>::value)

#else  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

#define BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(U, V, DEFAULT)             DEFAULT
#define BSLSTL_UNEXPECTED_IS_NOTHROW_CONSTRUCTIBLE(U, V, DEFAULT)     DEFAULT
#define BSLSTL_UNEXPECTED_IS_ASSIGNABLE(U, V, DEFAULT)                DEFAULT
#define BSLSTL_UNEXPECTED_IS_DEFAULT_CONSTRUCTIBLE(U, DEFAULT)        DEFAULT
#define BSLSTL_UNEXPECTED_IS_MOVE_CONSTRUCTIBLE(U, DEFAULT)           DEFAULT
#define BSLSTL_UNEXPECTED_IS_COPY_ASSIGNABLE(U, DEFAULT)              DEFAULT
#define BSLSTL_UNEXPECTED_IS_MOVE_ASSIGNABLE(U, DEFAULT)              DEFAULT
#define BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(U, DEFAULT)      DEFAULT
#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(U, DEFAULT) DEFAULT
#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(U, DEFAULT) DEFAULT
#define BSLSTL_UNEXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(U, DEFAULT)       DEFAULT
#define BSLSTL_UNEXPECTED_IS_SWAPPABLE(U, DEFAULT)                    DEFAULT
#define BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE(U, DEFAULT)            DEFAULT

#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY else

// The traits below are available from `bsl` in every language mode.

#define BSLSTL_UNEXPECTED_IS_SAME(U, V)                                       \
    (bsl::is_same<U, V>::value)

#define BSLSTL_UNEXPECTED_IS_VOID(U)                                          \
    (bsl::is_void<U>::value)

#define BSLSTL_UNEXPECTED_IS_COPY_CONSTRUCTIBLE(U)                            \
    (bsl::is_copy_constructible<U>::value)

#define BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(U)                    \
    (bsl::is_nothrow_move_constructible<U>::value)

namespace bsl {

                            // ====================
                            // Forward declarations
                            // ====================

template <class t_ERROR_TYPE>
class unexpected;

/// This component-private trait has a `value` of `true` if the specified type
/// is a specialization of `bsl::unexpected`, and `false` otherwise.  The
/// constraints on `t_ERROR_TYPE` use it.
template <class t_ERROR_TYPE>
struct Unexpected_IsBslUnexpected : bsl::false_type {
};

template <class t_ERROR_TYPE>
struct Unexpected_IsBslUnexpected<unexpected<t_ERROR_TYPE> > : bsl::true_type {
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE

/// This component-private trait has a `value` of `true` if an expression of
/// type `const t_LHS&` can be compared with an expression of type
/// `const t_RHS&` using `operator==` and the result is convertible to `bool`,
/// and `false` otherwise.  Note that, unlike writing the `decltype` expression
/// directly in a constraint, this trait is well-formed when either operand
/// type is `void` (in which case `value` is `false`), which is what allows the
/// comparison operators to be declared uniformly for `bsl::expected<void, E>`
/// and for the primary template.
template <class t_LHS, class t_RHS, class = void>
struct Unexpected_IsEqualityComparable : bsl::false_type {
};

template <class t_LHS, class t_RHS>
struct Unexpected_IsEqualityComparable<
    t_LHS,
    t_RHS,
    bsl::void_t<decltype(std::declval<const t_LHS&>() ==
                         std::declval<const t_RHS&>())> >
: bsl::is_convertible<decltype(std::declval<const t_LHS&>() ==
                               std::declval<const t_RHS&>()),
                      bool> {
};

/// This component-private trait has a `value` of `true` if an expression of
/// type `const t_LHS&` can be compared with an expression of type
/// `const t_RHS&` using `operator!=` and the result is convertible to `bool`,
/// and `false` otherwise.  See `Unexpected_IsEqualityComparable`.
template <class t_LHS, class t_RHS, class = void>
struct Unexpected_IsInequalityComparable : bsl::false_type {
};

template <class t_LHS, class t_RHS>
struct Unexpected_IsInequalityComparable<
    t_LHS,
    t_RHS,
    bsl::void_t<decltype(std::declval<const t_LHS&>() !=
                         std::declval<const t_RHS&>())> >
: bsl::is_convertible<decltype(std::declval<const t_LHS&>() !=
                               std::declval<const t_RHS&>()),
                      bool> {
};


#else  // BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE

// Without `decltype` there is no way to detect whether two types are
// comparable, so -- as with the other constraints in this component -- these
// traits degrade to "constraint not enforced", and a misuse becomes a hard
// error inside the operator rather than an overload-resolution failure.

template <class t_LHS, class t_RHS, class = void>
struct Unexpected_IsEqualityComparable : bsl::true_type {
};

template <class t_LHS, class t_RHS, class = void>
struct Unexpected_IsInequalityComparable : bsl::true_type {
};

#endif  // BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE

#ifdef BSLS_COMPILERFEATURES_SUPPORT_VARIABLE_TEMPLATES

template <class t_TYPE>
BSLS_KEYWORD_INLINE_VARIABLE
constexpr bool Unexpected_IsBslUnexpected_v =
                                     Unexpected_IsBslUnexpected<t_TYPE>::value;

template <class t_LHS, class t_RHS>
BSLS_KEYWORD_INLINE_VARIABLE
constexpr bool Unexpected_IsEqualityComparable_v =
                         Unexpected_IsEqualityComparable<t_LHS, t_RHS>::value;

template <class t_LHS, class t_RHS>
BSLS_KEYWORD_INLINE_VARIABLE
constexpr bool Unexpected_IsInequalityComparable_v =
                     Unexpected_IsInequalityComparable<t_LHS,
                                                       t_RHS>::value;

#endif  // BSLS_COMPILERFEATURES_SUPPORT_VARIABLE_TEMPLATES

// ============================================================================
//          Section: Definition of Allocator-Aware `Unexpected_Base`
// ============================================================================

// This macro is `undef`d after this class declaration - it exists solely as an
// aid to formatting.
#define UNEXPECTED_USES_BSLMA BloombergLP::bslma::UsesBslmaAllocator

                           // =====================
                           // class Unexpected_Base
                           // =====================

/// This component-private class template provides the data members and
/// constructors for `bsl::unexpected`.  The primary template is instantiated
/// when `t_ERROR_TYPE` is allocator-aware, and uses a
/// `ConstructorProxy<t_ERROR_TYPE>` for storage.

template <class t_ERROR_TYPE,
          bool t_USES_BSLMA_ALLOC = UNEXPECTED_USES_BSLMA<t_ERROR_TYPE>::value>
class Unexpected_Base {

  private:
    // DATA
    BloombergLP::bslalg::ConstructorProxy<t_ERROR_TYPE>
        d_errorProxy;  // the contained error value

  protected:
    // TYPES
    typedef bsl::allocator<> AllocType;

  public:
    // TYPES
    typedef bsl::allocator<> allocator_type;

    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(Unexpected_Base,
                                   BloombergLP::bslma::UsesBslmaAllocator);
    BSLMF_NESTED_TRAIT_DECLARATION(Unexpected_Base,
                                   BloombergLP::bslmf::UsesAllocatorArgT);

    // CREATORS

    /// Create an `Unexpected_Base` object with the value of the specified
    /// `original` object.
    Unexpected_Base(const Unexpected_Base& original);

    /// Create an `Unexpected_Base` object with the value of the specified
    /// `original` object using move semantics, using the allocator of
    /// `original` (if `t_ERROR_TYPE` is allocator-aware) to supply memory.
    Unexpected_Base(BloombergLP::bslmf::MovableRef<Unexpected_Base> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE));

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args`.
    template <class... t_ARGS>
    explicit Unexpected_Base(
                            bsl::in_place_t,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il` and the specified
    /// `args` (if any).
    template <class t_LIST, class... t_ARGS>
    explicit Unexpected_Base(
                            bsl::in_place_t,
                            std::initializer_list<t_LIST>                il,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Create an `Unexpected_Base` object with the specified `error` value,
    /// using the specified `allocator` to supply memory.
    explicit Unexpected_Base(bsl::allocator_arg_t,
                             AllocType            allocator,
                             const t_ERROR_TYPE&  error);
    explicit Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args`, using the specified
    /// `allocator` to supply memory.
    template <class... t_ARGS>
    Unexpected_Base(bsl::allocator_arg_t,
                    AllocType                                    allocator,
                    bsl::in_place_t,
                    BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il` and the specified
    /// `args` (if any), using the specified `allocator` to supply memory.
    template <class t_LIST, class... t_ARGS>
    Unexpected_Base(bsl::allocator_arg_t,
                    AllocType                                    allocator,
                    bsl::in_place_t,
                    std::initializer_list<t_LIST>                il,
                    BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    // ACCESSORS

    /// Return a copy of this object's allocator.  Note that, because this is
    /// declared only in the allocator-aware specialization, `unexpected`
    /// inherits it exactly when `t_ERROR_TYPE` is allocator-aware.
    BSLA_NODISCARD bsl::allocator<>
    get_allocator() const BSLS_KEYWORD_NOEXCEPT;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this object.
    BSLA_NODISCARD const t_ERROR_TYPE&  error() const& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&        error() & BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD const t_ERROR_TYPE&& error() const&& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&&       error() && BSLS_KEYWORD_NOEXCEPT;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this object.  Note that the
    /// standard's two rvalue-qualified overloads need ref-qualifiers, so in
    /// this language mode `error()` on an rvalue returns an lvalue
    /// reference.
    BSLA_NODISCARD const t_ERROR_TYPE&  error() const BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&        error() BSLS_KEYWORD_NOEXCEPT;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
};

#undef UNEXPECTED_USES_BSLMA

// ============================================================================
//       Section: Definition of Non-Allocator-Aware `Unexpected_Base`
// ============================================================================

                    // ====================================
                    // class Unexpected_Base<t_TYPE, false>
                    // ====================================

/// This specialization of `Unexpected_Base` serves a `t_ERROR_TYPE` that is
/// not allocator-aware.  It stores the error in a plain `t_ERROR_TYPE` data
/// member.  Its allocator-extended constructors cannot be called: nothing
/// converts to `AllocType`, which is protected besides.
template <class t_ERROR_TYPE>
class Unexpected_Base<t_ERROR_TYPE, false> {

  private:
    // DATA
    t_ERROR_TYPE d_error;  // the contained error value

  protected:
    // PROTECTED TYPES

    /// The allocator-extended constructors below declare a parameter of this
    /// type, so that their signatures line up with the allocator-aware
    /// specialization's.  Nothing converts to it, so none of them can be
    /// called.
    /// Note that this specialization deliberately declares no
    /// `allocator_type`: `bsl::unexpected<t_ERROR_TYPE>::allocator_type` must
    /// not exist when `t_ERROR_TYPE` is not allocator-aware, and a member
    /// naming a type that nothing can construct is worse than no member.
    struct AllocType {
      private:
        // NOT IMPLEMENTED

        /// This constructor prevents `AllocType` from being an aggregate.
        explicit AllocType(int) BSLS_KEYWORD_DELETED;
    };

  public:
    // TRAITS

    // Note that this type does not have the `UsesAllocatorArgT` trait, since
    // it does not actually use the allocator argument in any of its
    // constructors.  This is important to avoid accidentally enabling
    // allocator-extended constructors for `unexpected` when `t_ERROR_TYPE` is
    // not allocator-aware.  BSLMF_NESTED_TRAIT_DECLARATION(Unexpected_Base,
    //                               BloombergLP::bslmf::UsesAllocatorArgT);

    // CREATORS

    /// Create an `Unexpected_Base` object with the value of the specified
    /// `original` object.
    BSLS_KEYWORD_CONSTEXPR Unexpected_Base(const Unexpected_Base& original);

    /// Create an `Unexpected_Base` object with the value of the specified
    /// `original` object using move semantics, using the allocator of
    /// `original` (if `t_ERROR_TYPE` is allocator-aware) to supply memory.
    BSLS_KEYWORD_CONSTEXPR
    Unexpected_Base(BloombergLP::bslmf::MovableRef<Unexpected_Base> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE));

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR explicit Unexpected_Base(
                            bsl::in_place_t,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il` and the specified
    /// `args` (if any).
    template <class t_LIST, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR explicit Unexpected_Base(
                            bsl::in_place_t,
                            std::initializer_list<t_LIST>                il,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Create an `Unexpected_Base` object with the specified `error` value.
    /// The specified `allocator` is ignored.
    BSLS_KEYWORD_CONSTEXPR explicit Unexpected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                const t_ERROR_TYPE&  error);
    BSLS_KEYWORD_CONSTEXPR explicit Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args`.  The specified
    /// `allocator` is ignored.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Unexpected_Base` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il` and the specified
    /// `args` (if any).  The specified `allocator` is ignored.
    template <class t_LIST, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        std::initializer_list<t_LIST>                il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    // ACCESSORS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this object.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR
    const t_ERROR_TYPE& error() const& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14
    t_ERROR_TYPE& error() & BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR
    const t_ERROR_TYPE&& error() const&& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14
    t_ERROR_TYPE&& error() && BSLS_KEYWORD_NOEXCEPT;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this object.  See the note on the
    /// allocator-aware specialization above.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR
    const t_ERROR_TYPE& error() const BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14
    t_ERROR_TYPE& error() BSLS_KEYWORD_NOEXCEPT;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
};

/// This class template is the STL-compliant `unexpected` type that carries the
/// error state of a `bsl::expected` object.  Its single template parameter,
/// `t_ERROR_TYPE`, is the type of the contained error, and the `error`
/// accessor returns it.  `t_ERROR_TYPE` must be a non-array object type; it
/// may not be a specialization of `bsl::unexpected`, nor cv-qualified, nor a
/// reference, nor a function.  This class is allocator-aware exactly when
/// `t_ERROR_TYPE` is, and then every constructor has an allocator-extended
/// counterpart naming the allocator that supplies memory for the contained
/// error for the lifetime of the object.  See
/// {Differences from (C++26) Standard} in the component-level documentation
/// above.
template <class t_ERROR_TYPE>
class unexpected : public Unexpected_Base<t_ERROR_TYPE> {
  private:
    // PRIVATE TYPES
    typedef Unexpected_Base<t_ERROR_TYPE> Base;

    BSLMF_ASSERT(!(bsl::is_array<t_ERROR_TYPE>::value));
    BSLMF_ASSERT(!(bsl::is_const<t_ERROR_TYPE>::value));
    BSLMF_ASSERT(!(bsl::is_function<t_ERROR_TYPE>::value));
    BSLMF_ASSERT(!(bsl::is_reference<t_ERROR_TYPE>::value));
    BSLMF_ASSERT(!BSLSTL_UNEXPECTED_IS_VOID(t_ERROR_TYPE));
    BSLMF_ASSERT(!(bsl::is_volatile<t_ERROR_TYPE>::value));
    BSLMF_ASSERT(!(bsl::Unexpected_IsBslUnexpected<t_ERROR_TYPE>::value));

    // PRIVATE CLASS DATA

    /// `true` if this `unexpected` is allocator-aware.
    static const bool k_USES_BSLMA =
            BloombergLP::bslma::UsesBslmaAllocator<t_ERROR_TYPE>::value;

  public:
    // TYPES

    // `allocator_type` is *inherited* from `Unexpected_Base`, which declares
    // it only in its allocator-aware specialization.  This type therefore has
    // an `allocator_type` exactly when `t_ERROR_TYPE` is allocator-aware, as
    // the table above promises, rather than always having one that sometimes
    // names an unusable placeholder.

    // TRAITS

    // `bslma::UsesBslmaAllocator` propagates from `Unexpected_Base` through
    // inheritance, but `bslmf::UsesAllocatorArgT` does not, so both are
    // declared again here.  Without the second one, the utilities that choose
    // between the leading- and trailing-allocator construction protocols --
    // `bslma::AllocatorUtil` and `bslalg::ConstructorProxy`, and hence every
    // AA container -- would see an allocator-aware type and reach for the
    // trailing-allocator constructor, which `unexpected` does not have.
    BSLMF_NESTED_TRAIT_DECLARATION_IF(unexpected,
                                      BloombergLP::bslma::UsesBslmaAllocator,
                                      k_USES_BSLMA);
    BSLMF_NESTED_TRAIT_DECLARATION_IF(unexpected,
                                      BloombergLP::bslmf::UsesAllocatorArgT,
                                      k_USES_BSLMA);

    // CREATORS

    /// Create an `unexpected` object with the same value as the specified
    /// `original`.  If `t_ERROR_TYPE` is allocator-aware, use the currently
    /// installed default allocator.  Note that this is never trivial, unlike
    /// the copy constructor in the standard, which is conditionally trivial.
    BSLS_KEYWORD_CONSTEXPR unexpected(const unexpected& original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Create an `unexpected` object with the same value as the specified
    /// `original`.  Use the specified `allocator` to supply memory if
    /// `t_ERROR_TYPE` is allocator-aware, and ignore it otherwise.  Note that
    /// this is never trivial, unlike the copy constructor in the standard,
    /// which is conditionally trivial.
    BSLS_KEYWORD_CONSTEXPR unexpected(bsl::allocator_arg_t,
                                      typename Base::AllocType allocator,
                                      const unexpected&        original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Move the contents of the specified `original` into this `unexpected`
    /// object.  If `t_ERROR_TYPE` is allocator-aware, take the allocator from
    /// `original`.  Note that this is never trivial, unlike the move
    /// constructor in the standard, which is conditionally trivial.
    BSLS_KEYWORD_CONSTEXPR
    unexpected(BloombergLP::bslmf::MovableRef<unexpected> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE))
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_move_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Move the contents of the specified `original` into this `unexpected`
    /// object.  Use the specified `allocator` to supply memory if
    /// `t_ERROR_TYPE` is allocator-aware, and ignore it otherwise.  Note that
    /// this is never trivial, unlike the move constructor in the standard,
    /// which is conditionally trivial.
    BSLS_KEYWORD_CONSTEXPR unexpected(
                          bsl::allocator_arg_t,
                          typename Base::AllocType                   allocator,
                          BloombergLP::bslmf::MovableRef<unexpected> original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_move_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Create an `unexpected` object holding the specified `error`.  Note
    /// that if `t_ERROR_TYPE` is allocator-aware, the contained error is
    /// constructed with the currently installed default allocator.
    template <class t_OTHER_ERROR_TYPE BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG(
                                                                 t_ERROR_TYPE)>
    BSLS_KEYWORD_CONSTEXPR explicit unexpected(
                  BSLS_COMPILERFEATURES_FORWARD_REF(t_OTHER_ERROR_TYPE) error,
                  typename bsl::enable_if<
                      BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                         t_OTHER_ERROR_TYPE,
                                                         true) &&
                      !BSLSTL_UNEXPECTED_IS_SAME(
                          typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                          unexpected<t_ERROR_TYPE>) &&
                      !BSLSTL_UNEXPECTED_IS_SAME(
                          typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                          in_place_t)>::type * = 0);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `unexpected` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args`.  Note that if
    /// `t_ERROR_TYPE` is allocator-aware, the contained error is constructed
    /// with the currently installed default allocator.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR explicit unexpected(
           bsl::in_place_t, BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_constructible<t_ERROR_TYPE, t_ARGS...>::value)
#endif
        ;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `unexpected` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il` and the specified
    /// `args` (if any).  Note that if `t_ERROR_TYPE` is allocator-aware, the
    /// contained error is constructed with the currently installed default
    /// allocator.
    template <class t_LIST, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR explicit unexpected(
                            bsl::in_place_t,
                            std::initializer_list<t_LIST>                il,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_constructible<t_ERROR_TYPE,
                                       std::initializer_list<t_LIST>&,
                                       t_ARGS...>::value)
#endif
        ;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Create an `unexpected` object with the specified `error` value using
    /// the specified `allocator`.  These allocator-extended constructors can
    /// be called only when `t_ERROR_TYPE` is allocator-aware.
    template <class t_OTHER_ERROR_TYPE BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG(
                                                                 t_ERROR_TYPE)>
    BSLS_KEYWORD_CONSTEXPR explicit unexpected(
               bsl::allocator_arg_t,
               typename Base::AllocType                              allocator,
               BSLS_COMPILERFEATURES_FORWARD_REF(t_OTHER_ERROR_TYPE) error,
               typename bsl::enable_if<
                   BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                      t_OTHER_ERROR_TYPE,
                                                      true) &&
                   !BSLSTL_UNEXPECTED_IS_SAME(
                       typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                       unexpected<t_ERROR_TYPE>) &&
                   !BSLSTL_UNEXPECTED_IS_SAME(
                       typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                       in_place_t)>::type * = 0);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `unexpected` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `args` and the specified
    /// `allocator`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR unexpected(
                        bsl::allocator_arg_t,
                        typename Base::AllocType                     allocator,
                        bsl::in_place_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_constructible<t_ERROR_TYPE, t_ARGS...>::value)
#endif
        ;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `unexpected` object with the result of constructing
    /// `t_ERROR_TYPE` in place with the specified `il`, the specified `args`
    /// and the specified `allocator`.
    template <class t_LIST, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR unexpected(
                        bsl::allocator_arg_t,
                        typename Base::AllocType                     allocator,
                        bsl::in_place_t,
                        std::initializer_list<t_LIST>                il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_constructible<t_ERROR_TYPE,
                                       std::initializer_list<t_LIST>&,
                                       t_ARGS...>::value)
#endif
        ;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    // Note that no destructor is declared: the implicitly-declared one does
    // exactly what the standard requires, is available in every language
    // mode, and remains trivial when `t_ERROR_TYPE`'s destructor is.

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs` object, and
    /// return a non-`const` reference to this object.  Note that the
    /// conditional triviality of this assignment operator is different from
    /// the standard.
    BSLS_KEYWORD_CONSTEXPR_CPP14 unexpected& operator=(const unexpected& rhs)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_copy_assignable<t_ERROR_TYPE>::value)
#endif
        ;

    /// Assign to this object the value of the specified `rhs` object, and
    /// return a non-`const` reference to this object.  The allocators of this
    /// object and `rhs` both remain unchanged.  The contents of `rhs` are
    /// either move-constructed into or move-assigned to this object.  `rhs` is
    /// left in a valid but unspecified state.  Note that the conditional
    /// triviality of this assignment operator is different from the standard.
    BSLS_KEYWORD_CONSTEXPR_CPP14
    unexpected& operator=(BloombergLP::bslmf::MovableRef<unexpected> rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
            BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, false))
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_move_assignable<t_ERROR_TYPE>::value)
#endif
        ;

    /// Swap the contents of this object with the contents of the specified
    /// `other` object.  This operation is available only if `t_ERROR_TYPE` is
    /// swappable.  The behavior is undefined unless `other` and `*this` have
    /// the same allocator.
    BSLS_KEYWORD_CONSTEXPR_CPP20 void swap(unexpected& other)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
               BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE(t_ERROR_TYPE, false));

    // ACCESSORS AND TYPES INHERITED FROM `Unexpected_Base`
    //
    // These come from the component-private base class, which is where the
    // allocator-aware and non-allocator-aware storage differ.  They are
    // repeated here, commented out, so that the whole contract of
    // `bsl::unexpected` can be read in one place; each is documented at its
    // real declaration.
    //
    //   typedef bsl::allocator<> allocator_type;  // only when AA
    //
    //   const t_ERROR_TYPE& error() const;  // 4 ref-qualified overloads,
    //                                       // 2 before C++11
    //   allocator_type get_allocator() const;     // only when AA
};

// FREE FUNCTIONS

// Note that these are free function templates, not hidden friends.  A hidden
// friend would need a default template argument, which C++03 forbids on a
// function template.  Every parameter of these is deduced, so the constraint
// lives in an `enable_if` on the return type instead.

/// Exchange the errors wrapped by the specified `x` and `y` objects.  This
/// function participates in overload resolution only if `t_ERROR_TYPE` is
/// swappable.  The behavior is undefined unless `x` and `y` have the same
/// allocator.
template <class t_ERROR_TYPE>
BSLS_KEYWORD_CONSTEXPR_CPP20
    typename bsl::enable_if<BSLSTL_UNEXPECTED_IS_SWAPPABLE(t_ERROR_TYPE, true),
                            void>::type
    swap(unexpected<t_ERROR_TYPE>& x, unexpected<t_ERROR_TYPE>& y)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE(t_ERROR_TYPE, false))
{
    x.swap(y);
}

/// Return `true` if the errors wrapped by the specified `x` and `y` are
/// equal, and `false` otherwise.
template <class t_ERROR_TYPE, class t_OTHER_ERROR_TYPE>
BSLS_KEYWORD_CONSTEXPR typename bsl::enable_if<
    Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_OTHER_ERROR_TYPE>::value,
    bool>::type
operator==(const unexpected<t_ERROR_TYPE>&       x,
           const unexpected<t_OTHER_ERROR_TYPE>& y)
{
    return x.error() == y.error();
}

/// Return `true` if the errors wrapped by the specified `x` and `y` are not
/// equal, and `false` otherwise.
template <class t_ERROR_TYPE, class t_OTHER_ERROR_TYPE>
BSLS_KEYWORD_CONSTEXPR typename bsl::enable_if<
    Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_OTHER_ERROR_TYPE>::value,
    bool>::type
operator!=(const unexpected<t_ERROR_TYPE>&       x,
           const unexpected<t_OTHER_ERROR_TYPE>& y)
{
    return !(x == y);
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CTAD
// Deduction guide
template <class t_ERROR_TYPE>
unexpected(t_ERROR_TYPE) -> unexpected<t_ERROR_TYPE>;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_CTAD

                              // ================
                              // class unexpect_t
                              // ================

/// This tag type selects the `bsl::expected` constructors that build the
/// contained error in place.  It has no data members.  Note that a C++23 build
/// reuses the `std` equivalents.
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP23_BASELINE_LIBRARY
using std::unexpect;
using std::unexpect_t;
#else  // BSLS_LIBRARYFEATURES_HAS_CPP23_BASELINE_LIBRARY
struct unexpect_t {
    /// Create an `unexpect_t` object.  Note that this is written out rather
    /// than explicitly defaulted, because `= default` is not available in
    /// C++03; an empty body is what the compiler would otherwise generate.
    BSLS_KEYWORD_CONSTEXPR explicit unexpect_t() {}
};

BSLS_KEYWORD_INLINE_CONSTEXPR unexpect_t unexpect = unexpect_t();
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP23_BASELINE_LIBRARY

// ============================================================================
//                           INLINE DEFINITIONS
// ============================================================================
                     // ----------------------------------
                     // class Unexpected_Base (AA primary)
                     // ----------------------------------

// CREATORS
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                                               const Unexpected_Base& original)
: d_errorProxy(original.d_errorProxy, AllocType())
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                      BloombergLP::bslmf::MovableRef<Unexpected_Base> original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                 BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE))
: d_errorProxy(
            BloombergLP::bslmf::MovableRefUtil::move(
                BSLSTL_UNEXPECTED_ACCESS(original).d_errorProxy),
            BloombergLP::bslma::AATypeUtil::getAllocatorFromSubobject<
                bsl::allocator<> >(BSLSTL_UNEXPECTED_ACCESS(original).error()))
{
    // Note that a move constructor propagates the allocator of `original`
    // (BDE convention), so this is a true move and does not allocate; passing
    // a default-constructed allocator here would silently rebind the contained
    // error to the default allocator and turn the move into a deep copy.
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
template <class... t_ARGS>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                             bsl::in_place_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)..., AllocType())
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
template <class t_LIST, class... t_ARGS>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                             bsl::in_place_t,
                             std::initializer_list<t_LIST>                il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)..., AllocType())
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                const t_ERROR_TYPE&  error)
: d_errorProxy(error, allocator)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error)
: d_errorProxy(BloombergLP::bslmf::MovableRefUtil::move(error), allocator)
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
template <class... t_ARGS>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)..., allocator)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
template <class t_LIST, class... t_ARGS>
inline
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::Unexpected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        std::initializer_list<t_LIST>                il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)..., allocator)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// ACCESSORS
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
const t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error()
    const& BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
t_ERROR_TYPE& bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error() &
    BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
t_ERROR_TYPE&& bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error(
                                                     ) && BSLS_KEYWORD_NOEXCEPT
{
    return BloombergLP::bslmf::MovableRefUtil::move(d_errorProxy.object());
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
const t_ERROR_TYPE&&
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error()
    const&& BSLS_KEYWORD_NOEXCEPT
{
    return BloombergLP::bslmf::MovableRefUtil::move(d_errorProxy.object());
}
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
const t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error() const
    BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
t_ERROR_TYPE& bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::error()
    BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

                    // ------------------------------------
                    // class Unexpected_Base<t_TYPE, false>
                    // ------------------------------------

// CREATORS
template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                                               const Unexpected_Base& original)
: d_error(original.d_error)
{
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                      BloombergLP::bslmf::MovableRef<Unexpected_Base> original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                 BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE))
: d_error(BloombergLP::bslmf::MovableRefUtil::move(
                                   BSLSTL_UNEXPECTED_ACCESS(original).d_error))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(bsl::in_place_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_error(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE>
template <class t_LIST, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                                            bsl::in_place_t,
                                            std::initializer_list<t_LIST> il,
           BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...                   args)
: d_error(il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                                                     bsl::allocator_arg_t,
                                                     AllocType,
                                                     const t_ERROR_TYPE& error)
: d_error(error)
{
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                            bsl::allocator_arg_t,
                            AllocType,
                            BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error)
: d_error(BloombergLP::bslmf::MovableRefUtil::move(error))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                             bsl::allocator_arg_t,
                             AllocType,
                             bsl::in_place_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_error(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE>
template <class t_LIST, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::Unexpected_Base<t_ERROR_TYPE, false>::Unexpected_Base(
                             bsl::allocator_arg_t,
                             AllocType,
                             bsl::in_place_t,
                             std::initializer_list<t_LIST>                il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_error(il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// ACCESSORS
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
const t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error() const& BSLS_KEYWORD_NOEXCEPT
{
    return d_error;
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error() & BSLS_KEYWORD_NOEXCEPT
{
    return d_error;
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
t_ERROR_TYPE&&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error() && BSLS_KEYWORD_NOEXCEPT
{
    return BloombergLP::bslmf::MovableRefUtil::move(d_error);
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
const t_ERROR_TYPE&&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error(
                                                ) const&& BSLS_KEYWORD_NOEXCEPT
{
    return BloombergLP::bslmf::MovableRefUtil::move(d_error);
}
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
const t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error() const BSLS_KEYWORD_NOEXCEPT
{
    return d_error;
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
t_ERROR_TYPE&
bsl::Unexpected_Base<t_ERROR_TYPE, false>::error() BSLS_KEYWORD_NOEXCEPT
{
    return d_error;
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

                              // ----------------
                              // class unexpected
                              // ----------------

// CREATORS
template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::unexpected<t_ERROR_TYPE>::unexpected(const unexpected& original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
: Base(static_cast<const Base&>(original))
{
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::unexpected<t_ERROR_TYPE>::unexpected(
                           BloombergLP::bslmf::MovableRef<unexpected> original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                 BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE))
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_move_constructible<t_ERROR_TYPE>::value)
#endif
: Base(BloombergLP::bslmf::MovableRefUtil::move(
                       static_cast<Base&>(BSLSTL_UNEXPECTED_ACCESS(original))))
{
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR bsl::unexpected<t_ERROR_TYPE>::unexpected(
                   bsl::allocator_arg_t                              tag,
                   typename Unexpected_Base<t_ERROR_TYPE>::AllocType allocator,
                   const unexpected&                                 original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
: Base(tag, allocator, original.error())
{
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::unexpected<t_ERROR_TYPE>::unexpected(
                   bsl::allocator_arg_t                              tag,
                   typename Unexpected_Base<t_ERROR_TYPE>::AllocType allocator,
                   BloombergLP::bslmf::MovableRef<unexpected>        original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_move_constructible<t_ERROR_TYPE>::value)
#endif
: Base(tag,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(
                                   BSLSTL_UNEXPECTED_ACCESS(original).error()))
{
}

template <class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::unexpected<t_ERROR_TYPE>::unexpected(
                  BSLS_COMPILERFEATURES_FORWARD_REF(t_OTHER_ERROR_TYPE) error,
                  typename bsl::enable_if<
                      BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                         t_OTHER_ERROR_TYPE,
                                                         true) &&
                      !BSLSTL_UNEXPECTED_IS_SAME(
                          typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                          unexpected<t_ERROR_TYPE>) &&
                      !BSLSTL_UNEXPECTED_IS_SAME(
                          typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                          in_place_t)>::type *)
: Base(bsl::in_place, BSLS_COMPILERFEATURES_FORWARD(t_OTHER_ERROR_TYPE, error))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR bsl::unexpected<t_ERROR_TYPE>::unexpected(
                             bsl::in_place_t                              tag,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_constructible<t_ERROR_TYPE, t_ARGS...>::value)
#endif
: Base(tag, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE>
template <class t_LIST, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR bsl::unexpected<t_ERROR_TYPE>::unexpected(
                             bsl::in_place_t                              tag,
                             std::initializer_list<t_LIST>                il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_constructible<t_ERROR_TYPE,
                                   std::initializer_list<t_LIST>&,
                                   t_ARGS...>::value)
#endif
: Base(tag, il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

template <class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR
bsl::unexpected<t_ERROR_TYPE>::unexpected(
               bsl::allocator_arg_t                                  tag,
               typename Unexpected_Base<t_ERROR_TYPE>::AllocType     allocator,
               BSLS_COMPILERFEATURES_FORWARD_REF(t_OTHER_ERROR_TYPE) error,
               typename bsl::enable_if<
                   BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                      t_OTHER_ERROR_TYPE,
                                                      true) &&
                   !BSLSTL_UNEXPECTED_IS_SAME(
                       typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                       unexpected<t_ERROR_TYPE>) &&
                   !BSLSTL_UNEXPECTED_IS_SAME(
                       typename bsl::remove_cvref<t_OTHER_ERROR_TYPE>::type,
                       in_place_t)>::type *)
: Base(tag,
       allocator,
       bsl::in_place,
       BSLS_COMPILERFEATURES_FORWARD(t_OTHER_ERROR_TYPE, error))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR bsl::unexpected<t_ERROR_TYPE>::unexpected(
                   bsl::allocator_arg_t                              tag,
                   typename Unexpected_Base<t_ERROR_TYPE>::AllocType allocator,
                   bsl::in_place_t                                   ip,
                   BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...      args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_constructible<t_ERROR_TYPE, t_ARGS...>::value)
#endif
: Base(tag, allocator, ip, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE>
template <class t_LIST, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR bsl::unexpected<t_ERROR_TYPE>::unexpected(
                   bsl::allocator_arg_t                              tag,
                   typename Unexpected_Base<t_ERROR_TYPE>::AllocType allocator,
                   bsl::in_place_t                                   ip,
                   std::initializer_list<t_LIST>                     il,
                   BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...      args)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_constructible<t_ERROR_TYPE,
                                   std::initializer_list<t_LIST>&,
                                   t_ARGS...>::value)
#endif
: Base(tag, allocator, ip, il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// MANIPULATORS

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::unexpected<t_ERROR_TYPE>&
bsl::unexpected<t_ERROR_TYPE>::operator=(const unexpected& rhs)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_copy_assignable<t_ERROR_TYPE>::value)
#endif
{
    this->error() = rhs.error();
    return *this;
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::unexpected<t_ERROR_TYPE>&
bsl::unexpected<t_ERROR_TYPE>::operator=(
                                BloombergLP::bslmf::MovableRef<unexpected> rhs)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
             BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, false))
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_move_assignable<t_ERROR_TYPE>::value)
#endif
{
    this->error() = BloombergLP::bslmf::MovableRefUtil::move(
                                    BSLSTL_UNEXPECTED_ACCESS(rhs).error());
    return *this;
}

template <class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20 void
bsl::unexpected<t_ERROR_TYPE>::swap(unexpected& other)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE(t_ERROR_TYPE, false))
{
    // Note that `bslalg::SwapUtil::swap` would do exactly this, but is not
    // itself `constexpr`, and the standard makes this member `constexpr` in
    // C++20.
    using std::swap;
    swap(this->error(), other.error());
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA_ALLOC>
inline
bsl::allocator<>
bsl::Unexpected_Base<t_ERROR_TYPE, t_USES_BSLMA_ALLOC>::get_allocator() const
    BSLS_KEYWORD_NOEXCEPT
{
    return BloombergLP::bslma::AATypeUtil::getAllocatorFromSubobject<
        bsl::allocator<> >(this->error());
}

}  // close namespace bsl

#undef BSLSTL_UNEXPECTED_ACCESS
#undef BSLSTL_UNEXPECTED_DEFAULT_TEMPLATE_ARG
#undef BSLSTL_UNEXPECTED_IS_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_NOTHROW_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_ASSIGNABLE
#undef BSLSTL_UNEXPECTED_IS_DEFAULT_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_MOVE_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_COPY_ASSIGNABLE
#undef BSLSTL_UNEXPECTED_IS_MOVE_ASSIGNABLE
#undef BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE
#undef BSLSTL_UNEXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_TRIVIALLY_DESTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_SWAPPABLE
#undef BSLSTL_UNEXPECTED_IS_NOTHROW_SWAPPABLE
#undef BSLSTL_UNEXPECTED_IS_SAME
#undef BSLSTL_UNEXPECTED_IS_VOID
#undef BSLSTL_UNEXPECTED_IS_COPY_CONSTRUCTIBLE
#undef BSLSTL_UNEXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE

#endif // End C++11 code

#endif  // INCLUDED_BSLSTL_UNEXPECTED

// ----------------------------------------------------------------------------
// Copyright 2026 Bloomberg Finance L.P.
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
