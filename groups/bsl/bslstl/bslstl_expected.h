// bslstl_expected.h                                                  -*-C++-*-

#ifndef INCLUDED_BSLSTL_EXPECTED
#define INCLUDED_BSLSTL_EXPECTED

#include <bsls_ident.h>
BSLS_IDENT("$Id: $")

//@PURPOSE: Provide a standard-compliant allocator-aware `expected` type.
//
//@CLASSES:
//  bsl::expected: allocator-aware implementation of `std::expected`
//
//@CANONICAL_HEADER: bsl_expected.h
//
//@SEE_ALSO: bslstl_unexpected, bslstl_badexpectedaccess
//
//@DESCRIPTION: This component provides `bsl::expected`, an allocator-aware
// implementation of the standard `std::expected`.  A `bsl::expected` holds
// either a value of type `t_EXPECTED_TYPE` or an error of type
// `t_ERROR_TYPE`, never both and never neither.  A function that may fail
// returns a `bsl::expected` in place of its result, and the caller checks
// which of the two it holds.
//
// When there is no question about having an error and no value could be
// available, use `bsl::unexpected` to encapsulate that error, which will
// implicitly convert to `bsl::expected` when needed (see `bslstl_unexpected`).
// That conversion uses the default allocator.  When the error needs a specific
// allocator, use `bsl::make_unexpected_error`, which constructs the
// `bsl::expected` directly, holding the error, using the supplied allocator.
//
// Calling `value()` on a `bsl::expected` that holds an error throws
// `bsl::bad_expected_access` (see `bslstl_badexpectedaccess`).
//
// `bsl::expected` is allocator-aware if either `t_EXPECTED_TYPE` or
// `t_ERROR_TYPE` is.  The allocator supplies memory to whichever of the value
// or the error the object holds.
//
///Differences from (C++26) Standard
///---------------------------------
// This section summarizes the key differences between this BDE implementation
// and the C++26 standard specification ([expected] in the C++ working draft).
// The primary distinction is that this implementation provides allocator
// support following BDE conventions, which is not part of the standard.
//
///`bsl::expected` Differences
///- - - - - - - - - - - - - -
// | Feature                | Standard            | BDE Implementation        |
// | :--------------------- | :------------------ | :------------------------ |
// | Allocator-awareness    | Not allocator-aware | AA if either type is AA   |
// | `*`, `->`, `error()`   | `noexcept`          | Not `noexcept` (1)        |
// | `emplace`              | `noexcept`          | Not if value is AA (2)    |
// | `value_or` return type | `T`                 | `T` less `volatile` (5)   |
// | constexpr              | All constexpr       | When not AA and C++20 (3) |
// | Cond. triv. copy/move  | Yes                 | Only in C++20 (4)         |
// | Cond. deleted cpy/mv   | Yes                 | Only in C++20 (4)         |
// | Monadic return type    | Deduced             | Fixed before C++17 (4)    |
// | Language level         | C++23               | C++03 onwards (4)         |
//
// 1. These accessors have narrow contracts, checked with `BSLS_ASSERT_OPT`,
//    so they are not `noexcept`.  `bsl::optional::operator*` makes the same
//    choice.  `has_value()` and `operator bool()` have wide contracts and
//    remain `noexcept`.
// 2. An allocator-aware type's move usually copies when the allocators differ,
//    and may throw.  Since `bsl::expected` has no empty state, `emplace` is
//    not `noexcept` when the value type is allocator-aware; if construction
//    throws, the object is unchanged.  It is then also offered only if the
//    value type is nothrow move constructible, or the error type is and the
//    value type is move assignable.
//    For the same reason, assigning a value or a `bsl::unexpected` that
//    changes the state does not count an allocator-aware alternative's
//    `noexcept` plain constructor: it is offered only if one of the two types
//    is nothrow move constructible, so that a failed build can be undone.
// 3. See {Constant Expressions} below.
// 4. See {Pre-C++20 Differences} below.
// 5. A `volatile`-qualified return type is deprecated.  `const` is kept.
//
///Constant Expressions
///- - - - - - - - - - -
// In C++20 and later, a `bsl::expected` whose value and error types are not
// allocator-aware -- including `bsl::expected<void, E>` -- can be used at
// compile time just like `std::expected`.  Allocators based on `bslma` are not
// usable during constant evaluation, so none of the operations of an
// allocator-aware `bsl::expected` are `constexpr`.
//
///Allocators and the Monadic Operations
///- - - - - - - - - - - - - - - - - - -
// The monadic operations -- `and_then`, `or_else`, `transform`, and
// `transform_error` -- take no allocator.  An `expected` that one of them
// builds, whether it carries this object's value or error onward or holds
// what `transform` or `transform_error` computed, is built with ordinary
// constructors.  An allocator-aware alternative in it therefore uses the
// currently installed default allocator, not this object's allocator.  An
// `expected` returned by the callable of `and_then` or `or_else` is returned
// as the callable built it.
//
///Pre-C++20 Differences
///- - - - - - - - - - -
// `bsl::expected`, `bsl::unexpected`, `bsl::unexpect_t`, and
// `bsl::bad_expected_access` are available in every language mode BDE
// supports, down to C++03.  Older modes lack some features, as listed below.
//
// Below C++20:
//
// * The copy and move operations are neither conditionally deleted nor
//   conditionally trivial, and the `in_place` and `unexpect` constructors are
//   unconstrained.  This implementation states those conditions with
//   `requires` clauses, which are C++20.  An older mode could get conditional
//   deletion from a storage layer whose special members are defaulted, as
//   `bsl::optional` does, but this implementation does not.  Traits such as
//   `bsl::is_copy_constructible` and `std::is_constructible` may therefore
//   answer `true` for an operation that fails to compile.  For the same
//   reason, an explicit instantiation instantiates every member, and so
//   requires the value and error types to support every operation, including
//   assignment and `swap`.
//
// * `swap` -- the member and the free function -- checks its constraint with
//   a static assertion, so a call that violates it fails to compile rather
//   than dropping out of overload resolution, and `std::is_swappable` may
//   answer `true`.  Below C++11 the constraint is not checked at all.
//
// * `bsl::expected` (including all specializations) is not usable during
//   constant evaluation, as that depends on the use of `std::construct_at`
//   and `constexpr` destructors.
//
// Below C++17:
//
// * The four monadic operations cannot deduce their return type, which needs
//   `std::invoke_result`.  Each returns the very `bsl::expected` it is called
//   on, and requires its callable to return that type -- or `t_EXPECTED_TYPE`
//   for `transform`, or `t_ERROR_TYPE` for `transform_error` -- possibly cv-
//   or reference-qualified.  A callable returning anything else is a hard
//   error.  Nor are the operations constrained on carrying this object's
//   value or error onward: one that cannot copy it fails to compile rather
//   than dropping out of overload resolution.  Note that `bsl::optional`
//   instead omits its monadic operations entirely before C++17.
//
// * An allocator-aware `bsl::expected` with a non-`void` value type can be
//   converted from another `bsl::expected` only if both its value type and
//   its error type are move constructible.  Without guaranteed copy elision,
//   the conversion moves a temporary that holds the value or error.
//
// Below C++11:
//
// * `bsl::expected` supports move emulation using `bslmf::MovableRef<T>`
//   instead of `T&&`.
//
// * Rvalue-qualified overloads of `operator*`, `value`, `error`, `value_or`,
//   and `error_or` are not available, and all uses of these functions will
//   have the behavior associated with calling through an lvalue reference.
//   `bslmf::MovableRef` emulates rvalue-reference parameters, not
//   ref-qualified member functions, so it cannot provide these overloads.
//   Code that inspects the returned type, e.g. with `decltype`, sees a
//   different type than in C++11 and later.
//
// * The constructors and assignment operators that take a forwarding
//   reference instead accept `const T&` and `bslmf::MovableRef<T>`, which
//   approximates a forwarding reference as closely as C++03 allows.  An
//   argument passed through `bslmf::MovableRefUtil::move` is moved, as in
//   C++11, but a temporary is copied where C++11 would move it.
//
// * A `bsl::expected` with a non-`void` value type, allocator-aware or not,
//   can be converted from another `bsl::expected` only if both its value type
//   and its error type are copy constructible.
//
// * An assignment that changes the state of a `bsl::expected` with a
//   non-`void` value type, where the new value or error's move is not known
//   not to throw, copies the value or error it replaces, so that it can
//   restore it if constructing the new one throws.  The type being replaced
//   must then be copy constructible.  Restoring it moves it
//   back, which for a type without `bslmf::MovableRef` support is a copy, and
//   that copy can throw too.  If it does, the object holds neither a value
//   nor an error: `has_value()` returns `false`, and the behavior of every
//   other accessor is undefined.  The same holds for a `swap` of a
//   `bsl::expected` holding a value with one holding an error, when neither
//   type's move is known not to throw.  It also holds for `emplace` on a
//   `bsl::expected` that holds an error, when the value type is
//   allocator-aware and neither type's move is known not to throw: the value
//   is then built in place.
//
// * The `rebind` alias template is not available.
//
// * Variadic functions are emulated (using `sim_cpp11_features`) and only
//   support up to `BSLSTL_EXPECTED_VARIADIC_LIMIT` (10) arguments.
//
// * Constraints that rely on `is_constructible`, `is_assignable`, or
//   `is_nothrow_*` traits are not expressed, and misuse will result in hard
//   errors that are not subject to SFINAE.  Code that detects such operations
//   with SFINAE sees a different answer than in C++11 and later.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Wrapping a Function That Returns an Error Code
///- - - - - - - - - - - - - - - - - - - - - - - - - - - - -
// Suppose we have a function in the usual BDE style: it loads its result into
// an output parameter and returns 0 on success, and a non-zero error code
// otherwise.
// ```
// /// Load into the specified `result` the `int` value of the specified
// /// null-terminated string `str`.  Return 0 on success, and a non-zero
// /// value, with no effect on `result`, if `str` does not hold an `int`.
// int parseInt(int *result, const char *str)
// {
//     char *end = 0;
//
//     errno = 0;
//     const long value = strtol(str, &end, 10);
//
//     if (end == str || '\0' != *end) {
//         return 1;                                                  // RETURN
//     }
//     if (ERANGE == errno || value < INT_MIN || value > INT_MAX) {
//         return 2;                                                  // RETURN
//     }
//     *result = static_cast<int>(value);
//     return 0;
// }
// ```
// Then, we wrap it in a function that returns a `bsl::expected<int, int>`,
// holding the parsed value on success, and the error code on failure:
// ```
// /// Return the `int` value of the specified null-terminated string `str`,
// /// or the non-zero error code from `parseInt` if `str` does not hold an
// /// `int`.
// bsl::expected<int, int> parseIntExpected(const char *str)
// {
//     int       value;
//     const int rc = parseInt(&value, str);
//
//     if (0 != rc) {
//         return bsl::unexpected<int>(rc);                           // RETURN
//     }
//     return value;
// }
// ```
// Next, we call it and check which of the two the result holds:
// ```
// void example1()
// {
//     bsl::expected<int, int> result = parseIntExpected("123");
//     assert(result);
//     assert(123 == *result);
//
//     bsl::expected<int, int> result2 = parseIntExpected("abc");
//     assert(!result2);
//     assert(1 == result2.error());
// ```
// Finally, `value()` on an object holding an error throws a
// `bsl::bad_expected_access` carrying that error:
// ```
//     try {
//         int value = result2.value();  // throws
//         assert(123 == value);         // not reached
//     }
//     catch (const bsl::bad_expected_access<int>& e) {
//         assert(1 == e.error());
//     }
// }
// ```
///Example 2: Supplying an Allocator
///- - - - - - - - - - - - - - - - -
// A `bsl::expected<bsl::string, bsl::string>` is allocator-aware, so it can be
// passed an allocator, which it passes to whichever string it holds.  First,
// we write a function that returns either the specified name or an error
// message, using the specified allocator in both cases:
// ```
// /// Return the specified `name`, or an error message if `name` is null or
// /// empty, using the specified `allocator` to supply memory.
// bsl::expected<bsl::string, bsl::string> checkName(
//                                            const char           *name,
//                                            bsl::allocator<char>  allocator)
// {
//     typedef bsl::expected<bsl::string, bsl::string> Result;
//
//     if (!name || '\0' == *name) {
//         // Returning a `bsl::unexpected` here would use the default
//         // allocator.  `bsl::make_unexpected_error` uses `allocator`.  Both
//         // types are named explicitly; deducing the error type from a
//         // string literal would deduce `const char *`, not `bsl::string`.
//
//         return bsl::make_unexpected_error<bsl::string, bsl::string>(
//                                                       bsl::allocator_arg,
//                                                       allocator,
//                                                       "Missing name");
//     }
//     return Result(bsl::allocator_arg, allocator, name);
// }
// ```
// Then, we call `checkName` with a test allocator, and check that each result
// uses it, whichever of the two strings it holds:
// ```
// void example2()
// {
//     bslma::TestAllocator alloc;
//
//     bsl::expected<bsl::string, bsl::string> result1 = checkName("Alice",
//                                                                 &alloc);
//     assert(result1.has_value());
//     assert("Alice" == result1.value());
//     assert(&alloc == result1.get_allocator().mechanism());
//     assert(&alloc == result1.value().get_allocator().mechanism());
//
//     bsl::expected<bsl::string, bsl::string> result2 = checkName(0, &alloc);
//     assert(!result2.has_value());
//     assert("Missing name" == result2.error());
//     assert(&alloc == result2.get_allocator().mechanism());
//     assert(&alloc == result2.error().get_allocator().mechanism());
//
//     bsl::expected<bsl::string, bsl::string> result3 = checkName("", &alloc);
//     assert(!result3.has_value());
//     assert("Missing name" == result3.error());
//     assert(&alloc == result3.get_allocator().mechanism());
//     assert(&alloc == result3.error().get_allocator().mechanism());
// }
// ```

#include <bslscm_version.h>

#include <bslstl_badexpectedaccess.h>
#include <bslstl_exception.h>

#include <bslstl_inplace.h>
#include <bslstl_optional.h>
#include <bslstl_unexpected.h>
#include <bslstl_utility.h>  // `as_const`
#include <bslstl_variant.h>

#include <bsla_nodiscard.h>

#include <bslalg_swaputil.h>

#include <bslma_aatypeutil.h>
#include <bslma_bslallocator.h>
#include <bslma_destructorguard.h>

#include <bslmf_allocatorargt.h>
#include <bslmf_assert.h>
#include <bslmf_decay.h>
#include <bslmf_invokeresult.h>
#include <bslmf_movableref.h>
#include <bslmf_isarray.h>
#include <bslmf_isconst.h>
#include <bslmf_isconvertible.h>
#include <bslmf_isfunction.h>
#include <bslmf_isnothrowmoveconstructible.h>
#include <bslmf_isreference.h>
#include <bslmf_issame.h>
#include <bslmf_isswappable.h>
#include <bslmf_isvoid.h>
#include <bslmf_isvolatile.h>
#include <bslmf_removecv.h>
#include <bslmf_removecvref.h>
#include <bslmf_removevolatile.h>
#include <bslmf_usesallocatorargt.h>
#include <bslmf_voidtype.h>

#include <bsls_assert.h>
#include <bsls_exceptionutil.h>
#include <bsls_keyword.h>
#include <bsls_platform.h>
#include <bsls_libraryfeatures.h>
#include <bsls_objectbuffer.h>
#include <bsls_util.h>

#include <new>       // placement `new`
#include <utility>  // `std::declval`, `std::forward`, `std::move`, `std::swap`

#ifndef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
// `std::swap` lived in `<algorithm>` before C++11 moved it to `<utility>`.
#include <algorithm>  // `std::swap`
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
#include <functional>  // `std::invoke`
#include <memory>  // `std::addressof`, `std::construct_at`, `std::destroy_at`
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

#include <bsls_compilerfeatures.h>

#if BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
// clang-format off
// Include version that can be compiled with C++03
// Generated on Mon Sep 21 14:54:22 2026
// Command line: sim_cpp11_features bslstl_expected.h

# define COMPILING_BSLSTL_EXPECTED_H
# include <bslstl_expected_cpp03.h>
# undef COMPILING_BSLSTL_EXPECTED_H

// clang-format on
#else

// The following macros are component-private, so it is an error for any of
// them to be defined before this header defines them.

#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
#error BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS is already defined!
#endif

#ifdef BSLSTL_EXPECTED_HAS_UNION_STORAGE
#error BSLSTL_EXPECTED_HAS_UNION_STORAGE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE
#error BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_ACCESS
#error BSLSTL_EXPECTED_ACCESS is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG
#error BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_NOTHROW_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_NOTHROW_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_ASSIGNABLE
#error BSLSTL_EXPECTED_IS_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE
#error BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE
#error BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE
#error BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE
#error BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_SWAPPABLE
#error BSLSTL_EXPECTED_IS_SWAPPABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE
#error BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_SAME
#error BSLSTL_EXPECTED_IS_SAME is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_VOID
#error BSLSTL_EXPECTED_IS_VOID is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_CONVERTIBLE
#error BSLSTL_EXPECTED_IS_CONVERTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_COPY_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_COPY_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE
#error BSLSTL_EXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT
#error BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT
#error BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT
#error BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT
#error BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED
#error BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED                 \
       is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED
#error BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED                \
       is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED
#error BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED
#error BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE
#error BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE
#error BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS
#error BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS is already defined!
#endif

#ifdef BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS
#error BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS is already defined!
#endif

#ifdef BSLSTL_EXPECTED_MONADIC_DECL
#error BSLSTL_EXPECTED_MONADIC_DECL is already defined!
#endif

#ifdef BSLSTL_EXPECTED_MONADIC_DEF
#error BSLSTL_EXPECTED_MONADIC_DEF is already defined!
#endif

/// This component-private macro is defined if and only if the language
/// provides P0848 conditionally-trivial special member functions -- that is,
/// a `requires` clause on a copy or move constructor or assignment operator.
/// That is how [expected] specifies those operations to be conditionally
/// deleted and conditionally trivial, and there is no pre-C++20 equivalent
/// that does not respecialize the whole storage layer, which is why
/// `bsl::optional` likewise provides conditional triviality only where the
/// library it delegates to does.  Where this macro is undefined, the copy and
/// move operations are declared unconditionally and are never trivial; see
/// {Pre-C++20 Differences}.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
#define BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS 1
#endif

/// This component-private macro is defined if and only if the language has
/// unrestricted unions, which a non-allocator-aware `bsl::expected` needs in
/// order to hold its alternatives in a raw union rather than in a
/// `bsl::variant`.  The raw union exists only so that such an `expected` can
/// be a literal type, which in any case requires C++20 (see {Pre-C++20
/// Differences}), so where unrestricted unions are unavailable the
/// `bsl::variant`-based primary template is used for every instantiation.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
#define BSLSTL_EXPECTED_HAS_UNION_STORAGE 1
#endif

/// This component-private macro is defined if and only if the hidden friend
/// `swap` states its C++20 constraint with `enable_if` on a function template
/// rather than with a `requires` clause.  MSVC 2022 crashes (C1001) on a
/// `requires` clause on a non-template friend.  A friend left unconstrained
/// fails to compile wherever it is instantiated for a type that cannot be
/// swapped, as an explicit instantiation does; a template is instantiated
/// only when called.
#if defined(BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS) &&                   \
    defined(BSLS_PLATFORM_CMP_MSVC)
#define BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE 1
#endif

// `bslmf::MovableRefUtil::access` is not itself `constexpr`, so a move
// operation that called it could not be used in a constant expression.  In
// C++11 and later a `MovableRef<T>` *is* a `T&&` and no accessor is needed, so
// this macro elides the call there.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
#define BSLSTL_EXPECTED_ACCESS(X) (X)
#else
#define BSLSTL_EXPECTED_ACCESS(X)                                             \
    BloombergLP::bslmf::MovableRefUtil::access(X)
#endif

// C++03 does not allow a default template argument on a *function* template.
// [expected] gives several of the members below one, but the argument is
// always deduced from a function argument, so dropping the default in C++03
// costs nothing.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DEFAULT_TEMPLATE_ARGS
#define BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(ARG) = ARG
#else
#define BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(ARG)
#endif

// ============================================================================
//                      `BSLSTL_EXPECTED_*` Macros
// ============================================================================

namespace BloombergLP {
namespace bslstl {

/// This component-private tag type is used as a trailing parameter type for
/// constrained constructors.  See Implementation Notes for more information.
struct Expected_ExpNoSuchType {
    // CREATORS

    /// Create an `Expected_ExpNoSuchType` object.  Note that the argument is
    /// not used.
    explicit BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_ExpNoSuchType(
                                                    int) BSLS_KEYWORD_NOEXCEPT;
};

// CREATORS
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_ExpNoSuchType::Expected_ExpNoSuchType(
                                                     int) BSLS_KEYWORD_NOEXCEPT
{
}

}  // close package namespace
}  // close enterprise namespace

// The constraints that [expected] places on `bsl::expected` and
// `bsl::unexpected` are expressed in terms of the C++11 type traits
// `is_constructible`, `is_assignable`, `is_nothrow_*`, and friends.  Those
// traits cannot be implemented without compiler support, and `bsl` does not
// provide them in a C++03 build, so -- exactly as `bslstl_optional` does --
// each is wrapped in a macro that yields the trait in C++11 and later and a
// caller-supplied `DEFAULT` (almost always `true`, i.e. "constraint not
// enforced") in C++03.  A C++03 misuse therefore produces a hard error inside
// the implementation rather than a clean overload-resolution failure.
//
// Note that the traits that `bsl` *does* provide in C++03 -- `is_same`,
// `is_convertible`, `is_void`, `is_copy_constructible`,
// `is_nothrow_move_constructible`, `enable_if`, `remove_cv`, and
// `remove_cvref` -- are used directly, spelled with `::value` rather than the
// `_v` variable templates, which are themselves a C++14 feature.

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

#define BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(U, V, DEFAULT)                       \
    (std::is_constructible<U, V>::value)

#define BSLSTL_EXPECTED_IS_NOTHROW_CONSTRUCTIBLE(U, V, DEFAULT)               \
    (std::is_nothrow_constructible<U, V>::value)

#define BSLSTL_EXPECTED_IS_ASSIGNABLE(U, V, DEFAULT)                          \
    (std::is_assignable<U, V>::value)

#define BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(U, DEFAULT)                  \
    (std::is_default_constructible<U>::value)

#define BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(U, DEFAULT)                     \
    (std::is_move_constructible<U>::value)

#define BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(U, DEFAULT)                        \
    (std::is_copy_assignable<U>::value)

#define BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(U, DEFAULT)                        \
    (std::is_move_assignable<U>::value)

#define BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(U, DEFAULT)                \
    (std::is_nothrow_move_assignable<U>::value)

#define BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(U, DEFAULT)           \
    (std::is_trivially_copy_constructible<U>::value)

#define BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(U, DEFAULT)           \
    (std::is_trivially_move_constructible<U>::value)

#define BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(U, DEFAULT)                 \
    (std::is_trivially_destructible<U>::value)

#define BSLSTL_EXPECTED_IS_SWAPPABLE(U, DEFAULT)                              \
    (bsl::is_swappable<U>::value)

#define BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(U, DEFAULT)                      \
    (bsl::is_nothrow_swappable<U>::value)

#else  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

#define BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(U, V, DEFAULT)             DEFAULT
#define BSLSTL_EXPECTED_IS_NOTHROW_CONSTRUCTIBLE(U, V, DEFAULT)     DEFAULT
#define BSLSTL_EXPECTED_IS_ASSIGNABLE(U, V, DEFAULT)                DEFAULT
#define BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(U, DEFAULT)        DEFAULT
#define BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(U, DEFAULT)           DEFAULT
#define BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(U, DEFAULT)              DEFAULT
#define BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(U, DEFAULT)              DEFAULT
#define BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(U, DEFAULT)      DEFAULT
#define BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(U, DEFAULT) DEFAULT
#define BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(U, DEFAULT) DEFAULT
#define BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(U, DEFAULT)       DEFAULT
#define BSLSTL_EXPECTED_IS_SWAPPABLE(U, DEFAULT)                    DEFAULT
#define BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(U, DEFAULT)            DEFAULT

#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY else

// The traits below are available from `bsl` in every language mode.

#define BSLSTL_EXPECTED_IS_SAME(U, V)                                         \
    (bsl::is_same<U, V>::value)

#define BSLSTL_EXPECTED_IS_VOID(U)                                            \
    (bsl::is_void<U>::value)

#define BSLSTL_EXPECTED_IS_CONVERTIBLE(U, V)                                  \
    (bsl::is_convertible<U, V>::value)

#define BSLSTL_EXPECTED_IS_COPY_CONSTRUCTIBLE(U)                              \
    (bsl::is_copy_constructible<U>::value)

#define BSLSTL_EXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE(U)                      \
    (bsl::is_nothrow_move_constructible<U>::value)

// Macros to define the enable_if conditions for conditionally explicit
// constructors.

#define BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(U, V)                 \
    typename bsl::enable_if<                                                  \
        !bsl::is_convertible<V, U>::value,                                    \
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

#define BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(U, V)                \
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(                          \
                          U,                                                  \
                          V) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

#define BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(U, V)                    \
    typename bsl::enable_if<                                                  \
        bsl::is_convertible<V, U>::value,                                     \
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

#define BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(U, V)                   \
    BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(                             \
                          U,                                                  \
                          V) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

// Macros for converting constructors from
// `expected<OTHER_VALUE, OTHER_ERROR>`.  These check both value and error type
// conversions.

#define BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(T, E, UF, GF)  \
    typename bsl::enable_if<                                                  \
        !(bsl::is_convertible<UF, T>::value && bsl::is_convertible<GF,        \
                                                                   E>::value),\
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

#define BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED(T, E, UF, GF) \
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(                   \
                         T,                                                   \
                         E,                                                   \
                         UF,                                                  \
                         GF) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

#define BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(T, E, UF, GF)     \
    typename bsl::enable_if<                                                  \
        (bsl::is_convertible<UF, T>::value && bsl::is_convertible<GF,         \
                                                                  E>::value), \
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

#define BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED(T, E, UF, GF)    \
    BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(                      \
                         T,                                                   \
                         E,                                                   \
                         UF,                                                  \
                         GF) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

// clang-format off

// Macro for value-constructing constructors.  These check that the type is not
// a tag type and is constructible.
#define BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(T, E, U)              \
    typename bsl::enable_if<                                                  \
        !bsl::is_same<typename bsl::remove_cvref<U>::type,                    \
                      bsl::in_place_t>::value &&                              \
        !bsl::is_same<typename bsl::remove_cvref<U>::type,                    \
                      bsl::expected<T, E> >::value &&                         \
        !bsl::is_same<typename bsl::remove_cvref<U>::type,                    \
                      bsl::unexpect_t>::value &&                              \
        !bsl::Unexpected_IsBslUnexpected<                                     \
                      typename bsl::remove_cvref<U>::type>::value &&          \
                      BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(T, U, true) &&         \
       (!bsl::is_same<typename bsl::remove_cv<T>::type, bool>::value ||       \
        !bsl::Expected_IsBslExpected<                                         \
                      typename bsl::remove_cvref<U>::type>::value),           \
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

// clang-format on

#define BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE(T, E, U)             \
    BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(                          \
                          T,                                                  \
                          E,                                                  \
                          U) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

// Macros for converting constructors from unexpected<G>.  These check that E
// is constructible from G(F).

#define BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(E, GF)                           \
    typename bsl::enable_if<                                                  \
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(E, GF, true),                        \
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type

#define BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(E, GF)                          \
    BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(                                     \
                         E,                                                   \
                         GF) = BloombergLP::bslstl::Expected_ExpNoSuchType(0)

namespace bsl {

                            // ====================
                            // Forward declarations
                            // ====================

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
class expected;
template <class t_EXPECTED_TYPE,
          class t_ERROR_TYPE,
          bool =
              BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value ||
              BloombergLP::bslma::UsesBslmaAllocator<t_ERROR_TYPE>::value>
class Expected_Base;

/// This template is an implementation detail used to detect whether a type is
/// a specialization of `bsl::expected`.
template <class t_TYPE>
struct Expected_IsBslExpected : bsl::false_type {
};

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
struct Expected_IsBslExpected<expected<t_EXPECTED_TYPE, t_ERROR_TYPE> >
: bsl::true_type {
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_VARIABLE_TEMPLATES

template <class t_TYPE>
BSLS_KEYWORD_INLINE_VARIABLE
BSLS_KEYWORD_CONSTEXPR_CPP14 bool Expected_IsBslExpected_v =
                                         Expected_IsBslExpected<t_TYPE>::value;

#endif  // BSLS_COMPILERFEATURES_SUPPORT_VARIABLE_TEMPLATES

/// `value` is `std::is_assignable_v<t_TYPE&, t_ARG>`, or `false` if `t_TYPE`
/// is `void`, in which case `t_TYPE&` cannot be formed at all.  Note that a
/// `requires` clause stops substituting once an atomic constraint fails.  The
/// `&&` of an `enable_if` condition is an ordinary expression, and substitutes
/// every operand.  So the `void` guard lives inside the trait, not beside it.
template <class t_TYPE,
          class t_ARG,
          bool t_IS_VOID = bsl::is_void<t_TYPE>::value>
struct Expected_IsRefAssignable
: bsl::integral_constant<bool,
                         BSLSTL_EXPECTED_IS_ASSIGNABLE(t_TYPE&, t_ARG, true)> {
};

template <class t_TYPE, class t_ARG>
struct Expected_IsRefAssignable<t_TYPE, t_ARG, true> : bsl::false_type {
};

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
/// Construct an object of the (template parameter) `t_TYPE` at the specified
/// `address` from the specified `args`, and return `address`.  Note that
/// `std::construct_at` is the only spelling of this that can be used during
/// constant evaluation, and it arrived only in C++20; before that a placement
/// `new` is the best available, and the non-allocator-aware `bsl::expected`
/// correspondingly loses its `constexpr` usability.
template <class t_TYPE, class... t_ARGS>
BSLS_KEYWORD_CONSTEXPR_CPP20 t_TYPE *Expected_ConstructAt(
                         t_TYPE                                       *address,
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...  args)
{
    // A cv-qualified value type is constructed through its unqualified type,
    // as `std::expected` does: neither `std::construct_at` nor a placement
    // `new` takes a pointer to a cv-qualified object.
    typedef typename bsl::remove_cv<t_TYPE>::type Bare;

    Bare *bare = const_cast<Bare *>(address);
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP20_BASELINE_LIBRARY
    return std::construct_at(bare,
                             BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
#else
    return ::new (static_cast<void *>(bare))
                   Bare(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
#endif
}
#endif

/// Destroy the object of the (template parameter) `t_TYPE` at the specified
/// `address`.  See `Expected_ConstructAt` on `constexpr` usability.
template <class t_TYPE>
BSLS_KEYWORD_CONSTEXPR_CPP20 void Expected_DestroyAt(t_TYPE *address)
{
    typedef typename bsl::remove_cv<t_TYPE>::type Bare;

    Bare *bare = const_cast<Bare *>(address);
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP20_BASELINE_LIBRARY
    std::destroy_at(bare);
#else
    bare->~Bare();
#endif
}

/// Return the address of the specified `object`, even if `t_TYPE` overloads
/// `operator&`.  Note that `std::addressof` became `constexpr` in C++17.
/// Earlier builds use `BSLS_UTIL_ADDRESSOF`, which bypasses an overloaded
/// `operator&` on MSVC -- the only platform where BDE supports one.
template <class t_TYPE>
BSLS_KEYWORD_CONSTEXPR_CPP17 t_TYPE *Expected_AddressOf(t_TYPE& object)
{
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
    return std::addressof(object);
#else
    return BSLS_UTIL_ADDRESSOF(object);
#endif
}

// ============================================================================
//             Section: Definition of Non-Void `Expected_Base`
// ============================================================================

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
/// Incomplete component-private placeholder standing in for "the type of a
/// reference to the contained value" when that value type is `void`.  It is
/// never defined and never used as an actual type; naming it merely keeps
/// expressions such as `std::invoke_result<F, ...>` well-formed in the
/// `void` case, where `void&` is not a type.
struct Expected_NoValueType;

/// This component-private trait provides the four reference types to the value
/// contained in an `expected<t_TYPE, ...>`, or `Expected_NoValueType` for each
/// of them when `t_TYPE` is `void`.
template <class t_TYPE>
struct Expected_ValueRef {
    typedef t_TYPE&        Lvalue;
    typedef const t_TYPE&  ConstLvalue;
    typedef t_TYPE&&       Rvalue;
    typedef const t_TYPE&& ConstRvalue;
};

template <>
struct Expected_ValueRef<void> {
    typedef Expected_NoValueType Lvalue;
    typedef Expected_NoValueType ConstLvalue;
    typedef Expected_NoValueType Rvalue;
    typedef Expected_NoValueType ConstRvalue;
};

template <>
struct Expected_ValueRef<const void> : Expected_ValueRef<void> {
};

template <>
struct Expected_ValueRef<volatile void> : Expected_ValueRef<void> {
};

template <>
struct Expected_ValueRef<const volatile void> : Expected_ValueRef<void> {
};

/// This component-private trait has a `type` member, `int`, if a monadic
/// operation can construct the alternative it propagates from the specified
/// `t_REFERENCE` to it: if `t_REFERENCE` is `Expected_NoValueType`, or the
/// unqualified referenced type is constructible from `t_REFERENCE`.  It has
/// no `type` otherwise.  The monadic operations name it in a defaulted
/// template parameter, as [expected.object.monadic] constrains them, so an
/// operation that cannot propagate drops out of overload resolution before
/// its return type is deduced.  The unused `t_FUNCTION` makes each use
/// depend on the operation's own template parameter, so the failure is a
/// substitution failure rather than an error.
template <class t_REFERENCE, class t_FUNCTION>
struct Expected_Propagates
: bsl::enable_if<
      std::disjunction<
          bsl::is_same<t_REFERENCE, Expected_NoValueType>,
          std::is_constructible<typename bsl::remove_cvref<t_REFERENCE>::type,
                                t_REFERENCE> >::value,
      int> {
};
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

/// Return `true`.  This overload is selected when the value type is `void`,
/// in which case two `expected` objects that both hold a value are equal.
template <class t_LHS, class t_RHS>
BSLS_KEYWORD_CONSTEXPR_CPP14 bool Expected_ValuesEqual(const t_LHS&,
                                                       const t_RHS&,
                                                       bsl::true_type)
{
    return true;
}

/// Return `true` if the values held by the specified `x` and `y` are equal.
/// Note that the C++17 implementation chooses between these two with
/// `if constexpr`; a run-time `if` will not do, because `*x` is ill-formed
/// when the value type is `void`.
template <class t_LHS, class t_RHS>
BSLS_KEYWORD_CONSTEXPR_CPP14 bool Expected_ValuesEqual(const t_LHS&    x,
                                                       const t_RHS&    y,
                                                       bsl::false_type)
{
    return static_cast<bool>(*x == *y);
}

/// This component-private trait provides the allocator type of an
/// `Expected_Base`: `bsl::allocator<>` for an allocator-aware instantiation,
/// and otherwise a type that no allocator converts to, so that the
/// allocator-extended constructors cannot be called.
template <bool t_USES_BSLMA>
struct Expected_AllocType {
    typedef bsl::allocator<> type;
};

template <>
struct Expected_AllocType<false> {
    struct type {
      private:
        // NOT IMPLEMENTED

        /// This constructor prevents `type` from being an aggregate.
        explicit type(int) BSLS_KEYWORD_DELETED;
    };
};

/// This component-private empty base class supplies the `allocator_type`
/// member of an allocator-aware `bsl::expected`, and supplies nothing
/// otherwise.  A BDE allocator-aware type has that member.  A
/// non-allocator-aware type must not.  Declaring it unconditionally with a
/// placeholder would make `bsl::expected<int, int>::allocator_type` name a
/// type nothing can construct -- a member that exists and cannot be used.
/// Inheriting it makes it absent instead.
template <bool t_USES_BSLMA>
struct Expected_AllocatorMember {

    // TYPES
    typedef bsl::allocator<> allocator_type;
};

template <>
struct Expected_AllocatorMember<false> {
};

/// Return `true` if the specified `x` and `y` use the same allocator.  The
/// overload selected by `bsl::true_type` serves an allocator-aware `t_BASE`;
/// the other serves one with no allocator, and always returns `true`.
template <class t_BASE>
inline
bool Expected_SameAllocator(const t_BASE& x, const t_BASE& y, bsl::true_type)
{
    return x.get_allocator() == y.get_allocator();
}

template <class t_BASE>
BSLS_KEYWORD_CONSTEXPR_CPP14 bool Expected_SameAllocator(const t_BASE&,
                                                         const t_BASE&,
                                                         bsl::false_type)
{
    return true;
}

                  // =======================================
                  // class Expected_AllocatorIgnoringStorage
                  // =======================================

/// This component-private class template is the storage of an
/// `Expected_Base` that is not allocator-aware: a `t_STORAGE` -- a
/// `bsl::variant` or a `bsl::optional` -- whose constructors also accept, and
/// ignore, the `AllocType` of that `Expected_Base`.  Nothing can create that
/// argument, so those constructors are never called.  They exist so that the
/// allocator-extended constructors of an explicitly instantiated,
/// non-allocator-aware `bsl::expected` compile: neither `bsl::variant` nor
/// `bsl::optional` accepts the argument itself.  This class adds no data, so
/// its copy, move, and assignment are those of `t_STORAGE`.
template <class t_STORAGE>
class Expected_AllocatorIgnoringStorage : public t_STORAGE {

  public:
    // CREATORS
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create a `t_STORAGE` from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_AllocatorIgnoringStorage(
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
    : t_STORAGE(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
    {
    }

    /// Create a `t_STORAGE` from the specified `args`.  The allocator
    /// argument is ignored.  Note that this constructor is not `constexpr`:
    /// its allocator parameter is not a literal type.
    template <class... t_ARGS>
    Expected_AllocatorIgnoringStorage(
                             bsl::allocator_arg_t,
                             Expected_AllocType<false>::type,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
    : t_STORAGE(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
    {
    }
#endif

#ifndef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    /// Create a `t_STORAGE` moved from the specified `original`.
    Expected_AllocatorIgnoringStorage(
                     BloombergLP::bslmf::MovableRef<
                                 Expected_AllocatorIgnoringStorage> original)
    : t_STORAGE(BloombergLP::bslmf::MovableRefUtil::move(
                  static_cast<t_STORAGE&>(
                     BloombergLP::bslmf::MovableRefUtil::access(original))))
    {
    }

    // MANIPULATORS

    /// Move-assign to this object the specified `rhs`, and return a
    /// reference providing modifiable access to this object.
    Expected_AllocatorIgnoringStorage& operator=(
                       BloombergLP::bslmf::MovableRef<
                                      Expected_AllocatorIgnoringStorage> rhs)
    {
        static_cast<t_STORAGE&>(*this) =
            BloombergLP::bslmf::MovableRefUtil::move(static_cast<t_STORAGE&>(
                          BloombergLP::bslmf::MovableRefUtil::access(rhs)));
        return *this;
    }
#endif
};

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
/// This component-private trait is `std::is_nothrow_constructible`, and is
/// `bsl::true_type` where that trait does not exist.  [expected] makes nothrow
/// constructibility a *hard* requirement on `emplace`, so a build that cannot
/// check it takes the caller's word.
template <class t_TARGET, class... t_ARGS>
struct Expected_IsNothrowConstructible
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
: bsl::integral_constant<
      bool,
      std::is_nothrow_constructible<t_TARGET, t_ARGS...>::value>
#else   // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
: bsl::true_type
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY else
{
};

/// This component-private trait is `true` if `emplace` on an `expected`
/// with the (template parameter) value type `t_EXPECTED_TYPE` and error type
/// `t_ERROR_TYPE` can make its change with a commit or rollback that cannot
/// throw, and `false` otherwise.  An allocator-aware value is built with the
/// object's allocator, which can throw even when the plain constructor that
/// `emplace`'s standard constraint checks cannot.  The value then needs a
/// non-throwing move to commit.  Otherwise the error needs one, to roll back
/// over an error, and the value must be move assignable, to commit over a
/// value.  Below C++11 this cannot be checked, and the trait is always
/// `true`; see {Pre-C++20 Differences}.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
struct Expected_CanCommitEmplace
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
: bsl::integral_constant<
      bool,
      !BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value ||
          bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
          (bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
           BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true))>
#else
: bsl::true_type
#endif
{
};

/// This component-private trait is `true` if a `t_TARGET` can be built from a
/// `t_ARG` without throwing, as the constraints of the state-changing
/// assignments from a value or an `unexpected` ask, and `false` otherwise.
/// An allocator-aware `t_TARGET` is built with the object's allocator, through
/// an allocator-extended constructor that can throw where the plain one the
/// standard checks cannot, so for it the trait is `false`.  The assignment
/// then needs a nothrow move of one of the two types, so that a failed build
/// can always be rolled back; see `Expected_VariantReinitStrategy`.  Below
/// C++11 this cannot be checked, and the trait is always `true`.
template <class t_TARGET, class t_ARG>
struct Expected_IsNothrowBuild
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
: bsl::integral_constant<
      bool,
      !BloombergLP::bslma::UsesBslmaAllocator<t_TARGET>::value &&
          std::is_nothrow_constructible<t_TARGET, t_ARG>::value>
#else
: bsl::true_type
#endif
{
};

/// This component-private trait is `true` if [expected.object.swap] allows
/// `swap` on an `expected` with the (template parameter) value type
/// `t_EXPECTED_TYPE` and error type `t_ERROR_TYPE`: both types are swappable
/// and move constructible, and at least one of them is nothrow move
/// constructible.  For a `void` value type only the error type is checked.
/// Below C++11 the swappability and move-constructibility checks are not
/// available, and only nothrow move constructibility is checked.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
struct Expected_SwapConstraint
: bsl::integral_constant<
      bool,
      BSLSTL_EXPECTED_IS_SWAPPABLE(t_EXPECTED_TYPE, true) &&
          BSLSTL_EXPECTED_IS_SWAPPABLE(t_ERROR_TYPE, true) &&
          BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
          BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
          (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
           bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)> {
};

template <class t_ERROR_TYPE>
struct Expected_SwapConstraint<void, t_ERROR_TYPE>
: bsl::integral_constant<
      bool,
      BSLSTL_EXPECTED_IS_SWAPPABLE(t_ERROR_TYPE, true) &&
          BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true)> {
};

template <class t_ERROR_TYPE>
struct Expected_SwapConstraint<const void, t_ERROR_TYPE>
: Expected_SwapConstraint<void, t_ERROR_TYPE> {
};

template <class t_ERROR_TYPE>
struct Expected_SwapConstraint<volatile void, t_ERROR_TYPE>
: Expected_SwapConstraint<void, t_ERROR_TYPE> {
};

template <class t_ERROR_TYPE>
struct Expected_SwapConstraint<const volatile void, t_ERROR_TYPE>
: Expected_SwapConstraint<void, t_ERROR_TYPE> {
};

#ifdef BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE
/// This component-private trait is `Expected_SwapConstraint`, made to depend
/// on the unused (template parameter) `t_DEFERRED`, so that a function
/// template can test it in a substitution failure rather than when its class
/// is instantiated.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, class t_DEFERRED>
struct Expected_DeferredSwapConstraint
: Expected_SwapConstraint<t_EXPECTED_TYPE, t_ERROR_TYPE> {
};
#endif

/// This component-private trait names the strategy that `reinitValue` and
/// `reinitError` must use to replace the engaged alternative with a
/// `t_TARGET` built from `t_ARGS`, without ever leaving the object in a
/// valueless state:
///
/// * 0 -- `t_TARGET` is nothrow constructible from `t_ARGS`, so build the new
///   alternative in place.
/// * 1 -- `t_TARGET` is nothrow *move* constructible, so build a temporary
///   first (if that throws, the object is untouched) and move it in.
/// * 2 -- neither, so stash the current alternative -- whose move is
///   guaranteed non-throwing by the constraints on every caller -- and put it
///   back if the construction throws.
///
/// Note that a run-time `if` will not do: the branches are not all
/// well-formed for every `t_TARGET`.  The C++17 implementation uses
/// `if constexpr`, and this trait tag-dispatches instead.
template <class t_TARGET, class... t_ARGS>
struct Expected_ReinitStrategy
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
: bsl::integral_constant<
      int,
      std::is_nothrow_constructible<t_TARGET, t_ARGS...>::value
          ? 0
          : (bsl::is_nothrow_move_constructible<t_TARGET>::value ? 1 : 2)>
#else   // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
// Without `is_nothrow_constructible` strategy 0 cannot be chosen safely.
// `bsl::is_nothrow_move_constructible` exists in C++03, so strategy 1 can.
// Strategy 2 relies on the other alternative's nothrow move, so it must not
// be chosen when only `t_TARGET`'s move is known not to throw.
: bsl::integral_constant<
      int,
      bsl::is_nothrow_move_constructible<t_TARGET>::value ? 1 : 2>
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY else
{
};

/// This component-private trait is the `Expected_ReinitStrategy` of the
/// `bsl::variant`-based `Expected_Base`.  That base builds an allocator-aware
/// alternative with its own allocator, through an allocator-extended
/// constructor, which can throw where the plain one cannot: the move of a
/// `bsl::string` copies when the allocators differ.  So it never builds an
/// allocator-aware `t_TARGET` in place.  It builds a temporary with this
/// object's allocator, whose move into place cannot throw, or stashes the
/// current alternative.
template <class t_TARGET, class... t_ARGS>
struct Expected_VariantReinitStrategy
: bsl::integral_constant<
      int,
      BloombergLP::bslma::UsesBslmaAllocator<t_TARGET>::value
          ? (bsl::is_nothrow_move_constructible<t_TARGET>::value ? 1 : 2)
          : Expected_ReinitStrategy<t_TARGET, t_ARGS...>::value> {
};
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
/// This component-private trait is `std::invoke_result<t_FUNCTION,
/// t_VALUE_REF>`, except that when `t_VALUE_REF` is the `void` placeholder it
/// is `std::invoke_result<t_FUNCTION>` -- the monadic operations on
/// `expected<void, E>` invoke their callable with no argument.
template <class t_FUNCTION, class t_VALUE_REF>
struct Expected_InvokeWithValue
: std::invoke_result<t_FUNCTION, t_VALUE_REF> {
};

template <class t_FUNCTION>
struct Expected_InvokeWithValue<t_FUNCTION, Expected_NoValueType>
: std::invoke_result<t_FUNCTION> {
};
#else   // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

// Before C++17 the monadic operations cannot deduce their return type.  That
// needs `std::invoke_result`, and ultimately `decltype`.  So each returns the
// very `bsl::expected` instantiation it is called on, and requires its
// callable to return that type -- or `t_EXPECTED_TYPE` for `transform`, or
// `t_ERROR_TYPE` for `transform_error`.  A cv-qualified or
// reference-qualified form of the required type is accepted too, since the
// `return` statement merely has to convert.  The requirement is enforced by
// that conversion rather than by a constraint, so a callable returning the
// wrong type is an error inside the operation rather than a clean
// overload-resolution failure -- the same tradeoff the rest of this component
// makes in an older language mode.  Note that `bsl::optional` instead declines
// to provide its monadic operations at all before C++17.
//
// These two helpers exist because the `void` and non-`void` value cases differ
// in whether the callable is passed an argument, and `if constexpr` -- which
// the C++17 implementation uses to choose -- is itself a C++17 feature.

/// Implement `bsl::expected`'s monadic operations for the specified `self`
/// and `func`, returning the (cv-unqualified, dereferenced) type of `self`.
/// These exist as free functions so that the macro that writes out each
/// ref-qualified overload can pass it a plain function name.
///
/// Where ref-qualifiers exist, `self` is a hand-written forwarding
/// reference -- not `BSLS_COMPILERFEATURES_FORWARD_REF`, which collapses to
/// `const T&` in a simulated C++03 build and would silently turn every
/// mutable access into a `const` one.  Called with `*this` from the `&`- and
/// `const&`-qualified operations, `self` binds as an lvalue and nothing here
/// moves; called with a moved `*this` from the `&&`- and `const&&`-qualified
/// operations, it binds as an rvalue, and every use of `self` below forwards
/// that, moving the value or error into `func` and into the propagated
/// result -- exactly as the C++17 implementation does.  Where ref-qualifiers
/// do not exist, there is no rvalue-qualified operation to call this from,
/// and `self` is the plain reference it has always been.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cvref<t_SELF>::type Expected_AndThen(
                           t_SELF&&                                      self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cvref<t_SELF>::type Expected_OrElse(
                           t_SELF&&                                      self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cvref<t_SELF>::type Expected_Transform(
                           t_SELF&&                                      self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cvref<t_SELF>::type Expected_TransformError(
                           t_SELF&&                                      self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cv<t_SELF>::type Expected_AndThen(
                           t_SELF&                                       self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cv<t_SELF>::type Expected_OrElse(
                           t_SELF&                                       self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cv<t_SELF>::type Expected_Transform(
                           t_SELF&                                       self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
template <class t_SELF, class t_FUNCTION>
typename bsl::remove_cv<t_SELF>::type Expected_TransformError(
                           t_SELF&                                       self,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
/// Invoke the specified `func` on the value held by the specified `self` and
/// return the result, for an `expected` whose value type is not `void`.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_AndThenImp(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::false_type)
{
    return BSLS_COMPILERFEATURES_FORWARD(
                    t_FUNCTION,
                    func)(*BSLS_COMPILERFEATURES_FORWARD(t_SELF, self));
}

/// Invoke the specified `func` with no argument and return the result, for an
/// `expected` whose value type is `void`.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_AndThenImp(
                            t_SELF&&,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::true_type)
{
    return BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)();
}

/// Invoke the specified `func` on the value held by the specified `self` and
/// return an engaged `t_RESULT` holding the result, for a non-`void` value
/// type.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_TransformImp(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::false_type)
{
    return t_RESULT(bsl::in_place,
                    BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)(
                         *BSLS_COMPILERFEATURES_FORWARD(t_SELF, self)));
}

/// Invoke the specified `func` with no argument and return an engaged
/// `t_RESULT`, for a `void` value type.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_TransformImp(
                            t_SELF&&,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::true_type)
{
    BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)();
    return t_RESULT();
}

// The monadic operations' shared implementations.  Each returns the
// cv-unqualified, dereferenced type of `self`, which is the `bsl::expected`
// instantiation the operation was called on.

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cvref<t_SELF>::type Expected_AndThen(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cvref<t_SELF>::type Result;
    if (!self.has_value()) {
        return Result(bsl::unexpect,
                      BSLS_COMPILERFEATURES_FORWARD(t_SELF, self).error());
                                                                      // RETURN
    }
    return Expected_AndThenImp<Result>(
                               BSLS_COMPILERFEATURES_FORWARD(t_SELF, self),
                               BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func),
                               bsl::is_void<typename Result::value_type>());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cvref<t_SELF>::type Expected_OrElse(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cvref<t_SELF>::type Result;
    if (self.has_value()) {
        return Result(BSLS_COMPILERFEATURES_FORWARD(t_SELF, self));
                                                                      // RETURN
    }
    return BSLS_COMPILERFEATURES_FORWARD(
                    t_FUNCTION,
                    func)(BSLS_COMPILERFEATURES_FORWARD(t_SELF, self).error());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cvref<t_SELF>::type Expected_Transform(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cvref<t_SELF>::type Result;
    if (!self.has_value()) {
        return Result(bsl::unexpect,
                      BSLS_COMPILERFEATURES_FORWARD(t_SELF, self).error());
                                                                      // RETURN
    }
    return Expected_TransformImp<Result>(
                               BSLS_COMPILERFEATURES_FORWARD(t_SELF, self),
                               BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func),
                               bsl::is_void<typename Result::value_type>());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cvref<t_SELF>::type Expected_TransformError(
                            t_SELF&&                                      self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cvref<t_SELF>::type Result;
    if (self.has_value()) {
        return Result(BSLS_COMPILERFEATURES_FORWARD(t_SELF, self));
                                                                      // RETURN
    }
    return Result(bsl::unexpect,
                  BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)(
                         BSLS_COMPILERFEATURES_FORWARD(t_SELF, self).error()));
}
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
/// Invoke the specified `func` on the value held by the specified `self` and
/// return the result, for an `expected` whose value type is not `void`.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_AndThenImp(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::false_type)
{
    return BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)(*self);
}

/// Invoke the specified `func` with no argument and return the result, for an
/// `expected` whose value type is `void`.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_AndThenImp(
                            t_SELF&,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::true_type)
{
    return BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)();
}

/// Invoke the specified `func` on the value held by the specified `self` and
/// return an engaged `t_RESULT` holding the result, for a non-`void` value
/// type.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_TransformImp(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::false_type)
{
    return t_RESULT(bsl::in_place,
                    BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION,
                                                  func)(*self));
}

/// Invoke the specified `func` with no argument and return an engaged
/// `t_RESULT`, for a `void` value type.
template <class t_RESULT, class t_SELF, class t_FUNCTION>
t_RESULT Expected_TransformImp(
                            t_SELF&,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func,
                            bsl::true_type)
{
    BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)();
    return t_RESULT();
}

// The monadic operations' shared implementations.  Each returns the
// cv-unqualified type of `self`, which is the `bsl::expected` instantiation
// the operation was called on.

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cv<t_SELF>::type Expected_AndThen(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cv<t_SELF>::type Result;
    if (!self.has_value()) {
        return Result(bsl::unexpect, self.error());                   // RETURN
    }
    return Expected_AndThenImp<Result>(
                               self,
                               BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func),
                               bsl::is_void<typename Result::value_type>());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cv<t_SELF>::type Expected_OrElse(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cv<t_SELF>::type Result;
    if (self.has_value()) {
        return Result(self);                                          // RETURN
    }
    return BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func)(self.error());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cv<t_SELF>::type Expected_Transform(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cv<t_SELF>::type Result;
    if (!self.has_value()) {
        return Result(bsl::unexpect, self.error());                   // RETURN
    }
    return Expected_TransformImp<Result>(
                               self,
                               BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func),
                               bsl::is_void<typename Result::value_type>());
}

template <class t_SELF, class t_FUNCTION>
inline
typename bsl::remove_cv<t_SELF>::type Expected_TransformError(
                            t_SELF&                                       self,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)
{
    typedef typename bsl::remove_cv<t_SELF>::type Result;
    if (self.has_value()) {
        return Result(self);                                          // RETURN
    }
    return Result(bsl::unexpect,
                  BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION,
                                                func)(self.error()));
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY else

/// This component-private trait provides `const t_TYPE&` for a non-`void`
/// `t_TYPE` and `void` for `void`, so that the converting constructors of
/// `bsl::expected` -- whose constraints mention `const U&` for the source
/// value type `U` -- can be declared uniformly for the `void` specialization.
template <class t_TYPE>
struct Expected_ConstRef {
    typedef const t_TYPE& type;
};

template <>
struct Expected_ConstRef<void> {
    typedef void type;
};

template <>
struct Expected_ConstRef<const void> : Expected_ConstRef<void> {
};

template <>
struct Expected_ConstRef<volatile void> : Expected_ConstRef<void> {
};

template <>
struct Expected_ConstRef<const volatile void> : Expected_ConstRef<void> {
};

// clang-format off

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

/// This component-private struct template implements the constraints from
/// [expected.object.cons]#18 for the converting constructors of
/// `bsl::expected<t_TYPE, t_ERROR>` from `bsl::expected<U, G>`, where
/// `U = remove_cvref_t<t_UF>` and `G = remove_cvref_t<t_GF>`.  `t_UF` is
/// `const U&` for the copy overload and `U` for the move overload; `t_GF`
/// is `const G&` for the copy overload and `G` for the move overload.
template <class t_TYPE, class t_ERROR, class t_UF, class t_GF>
struct Expected_ConstructsFromExpected {
  private:
    typedef expected<typename bsl::remove_cvref<t_UF>::type,
                     typename bsl::remove_cvref<t_GF>::type >
        ExpectedSource;

  public:
    static const bool value =
        // (18.1) is_constructible_v<T, UF>; vacuously satisfied when the
        // value type of the source and the target are both `void`
        ((bsl::is_void<t_TYPE>::value && bsl::is_void<t_UF>::value) ||
         BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_TYPE, t_UF, true)) &&
        // (18.2) is_constructible_v<E, GF>
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR, t_GF, true) &&
        // (18.3) if T is not cv bool,
        //   converts-from-any-cvref<T, expected<U, G>> is false
        (bsl::is_same<typename bsl::remove_cv<t_TYPE>::type, bool>::value ||
         !(BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_TYPE, ExpectedSource&, true) ||
           std::is_convertible<ExpectedSource&, t_TYPE>::value ||
           BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_TYPE, ExpectedSource, true) ||
           std::is_convertible<ExpectedSource, t_TYPE>::value ||
           BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_TYPE, const ExpectedSource&,
                                            true) ||
           std::is_convertible<const ExpectedSource&,
                                 t_TYPE>::value ||
           BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_TYPE, const ExpectedSource,
                                            true) ||
           std::is_convertible<const ExpectedSource,
                                 t_TYPE>::value)) &&
        // (18.4)-(18.7)
        !BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(unexpected<t_ERROR>, ExpectedSource&,
                                                     true) &&
        !BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(unexpected<t_ERROR>, ExpectedSource,
                                                     true) &&
        !BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(unexpected<t_ERROR>,
                                                const ExpectedSource&, true) &&
        !BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(unexpected<t_ERROR>,
                                                   const ExpectedSource, true);
};

#else  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

template <class t_TYPE, class t_ERROR, class t_UF, class t_GF>
struct Expected_ConstructsFromExpected {
    static const bool value = true;
};

#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY

// clang-format on

                            // ===================
                            // class Expected_Base
                            // ===================

/// This component-private class template provides the data members and
/// constructors for `bsl::expected` when `t_EXPECTED_TYPE` is not `void`.  The
/// primary template uses a `bsl::variant<t_EXPECTED_TYPE, t_ERROR_TYPE>` for
/// storage.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
class Expected_Base : public Expected_AllocatorMember<t_USES_BSLMA> {

  private:
    // PRIVATE TYPES
    typedef variant<t_EXPECTED_TYPE, t_ERROR_TYPE> ValueVariant;

    typedef typename bsl::conditional<
                       t_USES_BSLMA,
                       ValueVariant,
                       Expected_AllocatorIgnoringStorage<ValueVariant> >::type
                                                                VariantStorage;

    // DATA
    VariantStorage d_variant;  // the contained value or error

    // PRIVATE MANIPULATORS

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Destroy the contained error and construct the contained value from the
    /// specified `args` (`reinitValue`), or destroy the contained value and
    /// construct the contained error from `args` (`reinitError`).  If the
    /// construction of the new alternative exits via an exception, this object
    /// is left unchanged.  The behavior is undefined unless this object is
    /// currently in the other state.  Note that `bsl::variant::emplace` alone
    /// would not do: it destroys the current alternative first, so a throwing
    /// construction would leave the variant -- and hence this object --
    /// "valueless by exception", a state that `std::expected` does not have
    /// and that these functions exist to avoid.  See [expected.object.assign]
    /// and its exposition-only `reinit-expected`.
    template <class... t_ARGS>
    void reinitValue(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
    template <class... t_ARGS>
    void reinitValueImp(bsl::integral_constant<int, 0>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);
    template <class... t_ARGS>
    void reinitValueImp(bsl::integral_constant<int, 1>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);
    template <class... t_ARGS>
    void reinitValueImp(bsl::integral_constant<int, 2>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);
    template <class... t_ARGS>
    void reinitError(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
    template <class... t_ARGS>
    void reinitErrorImp(bsl::integral_constant<int, 0>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);
    template <class... t_ARGS>
    void reinitErrorImp(bsl::integral_constant<int, 1>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);
    template <class... t_ARGS>
    void reinitErrorImp(bsl::integral_constant<int, 2>,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...);

    /// Make this object hold a value constructed from the specified `args`,
    /// as `emplace` documents.  The overload selected by `bsl::false_type`,
    /// for a value type that is not allocator-aware, builds the value in
    /// place, which cannot throw.  The other builds it with this object's
    /// allocator in a temporary first.
    template <class... t_ARGS>
    void emplaceValue(bsl::false_type,
                      BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
    template <class... t_ARGS>
    void emplaceValue(bsl::true_type,
                      BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Make this object, which holds an error, hold a value constructed from
    /// the specified `args`, building the value with this object's
    /// allocator.  The overload selected by `bsl::true_type` leaves this
    /// object unchanged if building the value throws; the other, used only
    /// below C++11, builds the value in place.
    template <class... t_ARGS>
    void emplaceOverError(bsl::true_type,
                          BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
    template <class... t_ARGS>
    void emplaceOverError(bsl::false_type,
                          BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create at the specified `address` a `ValueVariant` holding the
    /// alternative selected by the specified `index`, constructed from the
    /// specified `args`.  The first overload -- chosen when `t_USES_BSLMA` is
    /// `true` -- gives the new variant this object's allocator, so that
    /// moving an alternative out of it neither allocates nor throws.  The
    /// second cannot: a variant with no allocator-aware alternative has no
    /// allocator-extended constructor, and below C++11 this template also
    /// serves the non-allocator-aware `expected`, which above C++11 has a
    /// storage layer of its own.  Note that the variant is built in place,
    /// not returned: before C++17, returning it would require it to be
    /// movable, and so would require every alternative to be movable, not
    /// only the one that is moved out of it.
    template <class t_INDEX, class... t_ARGS>
    void emplaceVariant(
                      ValueVariant                                *address,
                      bsl::true_type,
                      t_INDEX                                      index,
                      BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args) const;
    template <class t_INDEX, class... t_ARGS>
    void emplaceVariant(
                      ValueVariant                                *address,
                      bsl::false_type,
                      t_INDEX                                      index,
                      BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args) const;
#endif

    /// Exchange the contents of this object, which holds a value, with those
    /// of the specified `other`, which holds an error and has the same
    /// allocator.  The overload selected by `bsl::true_type` moves the error
    /// into a temporary first, and is used when `t_ERROR_TYPE`'s move cannot
    /// throw; the other moves the value.  If moving the other alternative
    /// throws, each object keeps its state and the stashed alternative is
    /// restored, but any change the throwing move made to its source remains.
    /// Note that `bsl::variant::swap` offers no such guarantee: it resets one
    /// operand before building the other's alternative in it.
    void swapMixedImp(Expected_Base& other, bsl::true_type);
    void swapMixedImp(Expected_Base& other, bsl::false_type);

    /// Replace the value this object holds with the specified `value`, built
    /// with this object's allocator, leaving `value` in a valid but
    /// unspecified state.  The overload selected by `bsl::true_type`, used
    /// when `t_EXPECTED_TYPE`'s move cannot throw, destroys the held value
    /// and moves `value` into its place.  The other move-assigns, so that a
    /// throw leaves this object holding a value.
    void replaceValue(t_EXPECTED_TYPE& value, bsl::true_type);
    void replaceValue(t_EXPECTED_TYPE& value, bsl::false_type);

  public:
    // TYPES

    /// The allocator type, for an allocator-aware instantiation.  Note that
    /// this is deliberately a type that no allocator converts to when
    /// `t_USES_BSLMA` is `false`, so that the allocator-extended constructors
    /// cannot be called -- the same device the non-allocator-aware
    /// specialization uses.
    typedef typename Expected_AllocType<t_USES_BSLMA>::type AllocType;

  private:
    // PRIVATE MANIPULATORS

    /// Return a reference providing modifiable access to the contained
    /// variant.  Note that `bsl::get` in C++03 does not accept the
    /// `VariantStorage` that holds it.
    BSLS_KEYWORD_CONSTEXPR_CPP14 ValueVariant& content();

    // PRIVATE ACCESSORS

    /// Return a reference providing non-modifiable access to the contained
    /// variant.
    BSLS_KEYWORD_CONSTEXPR_CPP14 const ValueVariant& content() const;

    // PRIVATE CLASS METHODS

    /// Return a `VariantStorage` holding the value or the error of the
    /// specified `other`, whichever it holds, copied or (for the
    /// `MovableRef` overloads) moved.  The overloads taking an `allocator`
    /// give the variant that allocator; the others give it the default
    /// allocator, if it is allocator-aware.  Note that the converting
    /// constructors initialize `d_variant` from the result: a conditional
    /// expression choosing between two variant temporaries would instead
    /// need a movable variant on compilers that do not elide through it, as
    /// MSVC does not, even in C++17.  Before C++17, returning the variant
    /// still needs it movable; see {Pre-C++20 Differences}.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    static VariantStorage convertVariant(
                const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    static VariantStorage convertVariant(
            AllocType                                               allocator,
            const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    static VariantStorage convertVariant(
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other);
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    static VariantStorage convertVariant(
                  AllocType allocator,
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other);

  public:
    // CREATORS

    /// Create an `Expected_Base` object with a value-initialized
    /// `t_EXPECTED_TYPE`.  If this `Expected_Base` is allocator-aware, the
    /// currently installed default allocator is used to supply memory.
    Expected_Base();

    /// Create an `Expected_Base` object with a value-initialized
    /// `t_EXPECTED_TYPE`.  If this `Expected_Base` is allocator-aware, the
    /// specified `allocator` is used to supply memory.
    Expected_Base(bsl::allocator_arg_t, AllocType allocator);

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object.  If this `Expected_Base` is allocator-aware, the
    /// currently installed default allocator is used to supply memory.  This
    /// constructor is defined as deleted unless `t_EXPECTED_TYPE` and
    /// `t_ERROR_TYPE` are copy constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(
                                                               t_EXPECTED_TYPE,
                                                               true) &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base& original)
        requires(
             bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base& original);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object.  If this `Expected_Base` is allocator-aware, the
    /// specified `allocator` is used to supply memory.
    Expected_Base(bsl::allocator_arg_t,
                  AllocType            allocator,
                  const Expected_Base& original);

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object using move semantics.  If this `Expected_Base` is
    /// allocator-aware, the allocator of `original` is used to supply
    /// memory.  This constructor participates in overload resolution only
    /// if both `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base(Expected_Base&& original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                       true) &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base(BloombergLP::bslmf::MovableRef<Expected_Base> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                  bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object using move semantics.  If this `Expected_Base` is
    /// allocator-aware, the specified `allocator` is used to supply
    /// memory.  This constructor participates in overload resolution only
    /// if both `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are move constructible.
    Expected_Base(bsl::allocator_arg_t,
                  AllocType       allocator,
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                  Expected_Base&& original
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                  BloombergLP::bslmf::MovableRef<Expected_Base> original
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
                  )
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                       true) &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
    ;

    /// Create an `Expected_Base` object from the specified `other` expected
    /// object with potentially different value and error types.  If this
    /// `Expected_Base` is allocator-aware, the currently installed default
    /// allocator is used to supply memory.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
                const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_Base` object from the specified `other` expected
    /// object with potentially different value and error types.  If this
    /// `Expected_Base` is allocator-aware, the specified `allocator` is
    /// used to supply memory.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_Base` object moved from the specified `other`
    /// expected object with potentially different value and error types.
    /// If this `Expected_Base` is allocator-aware, the currently installed
    /// default allocator is used to supply memory.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
                 BSLMF_MOVABLEREF_DEDUCE(
                     expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other);

    /// Create an `Expected_Base` object moved from the specified `other`
    /// expected object with potentially different value and error types.
    /// If this `Expected_Base` is allocator-aware, the specified
    /// `allocator` is used to supply memory.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
                 bsl::allocator_arg_t,
                 AllocType allocator,
                 BSLMF_MOVABLEREF_DEDUCE(
                     expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other);

    /// Create an `Expected_Base` object with the specified `value`.  If
    /// this `Expected_Base` is allocator-aware, the currently installed
    /// default allocator is used to supply memory.
    template <class t_VALUE>
    explicit Expected_Base(BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value);

    /// Create an `Expected_Base` object with the specified `value`.  If
    /// this `Expected_Base` is allocator-aware, the specified `allocator`
    /// is used to supply memory.
    template <class t_VALUE>
    explicit Expected_Base(
                          bsl::allocator_arg_t,
                          AllocType                                  allocator,
                          BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value);

    /// Create an `Expected_Base` object with the value of the specified
    /// `error` object.  If this `Expected_Base` is allocator-aware, the
    /// currently installed default allocator is used to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_Base` object with the value of the specified
    /// `error` object.  If this `Expected_Base` is allocator-aware, the
    /// specified `allocator` is used to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(bsl::allocator_arg_t,
                           AllocType                             allocator,
                           const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_Base` object with the specified `error`.  If
    /// this `Expected_Base` is allocator-aware, the currently installed
    /// default allocator is used to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

    /// Create an `Expected_Base` object with the specified `error`.  If
    /// this `Expected_Base` is allocator-aware, the specified `allocator`
    /// is used to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    explicit Expected_Base(
     bsl::allocator_arg_t,
     AllocType                                               allocator,
     BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `args`.
    /// If this `Expected_Base` is allocator-aware, the currently installed
    /// default allocator is used to supply memory.
    template <class... t_ARGS>
    explicit Expected_Base(bsl::in_place_t,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `args`.
    /// If this `Expected_Base` is allocator-aware, the specified
    /// `allocator` is used to supply memory.
    template <class... t_ARGS>
    explicit Expected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `il` and
    /// `args`.  This constructor participates in overload resolution only if
    /// `t_EXPECTED_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    explicit Expected_Base(bsl::in_place_t,
                           std::initializer_list<t_INIT_LIST_TYPE>      il,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create an `Expected_Base` object in the value state using the specified
    /// `allocator`, direct-initializing the contained value from the specified
    /// `il` and `args`.  This constructor participates in overload resolution
    /// only if `t_EXPECTED_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`, and
    /// `t_EXPECTED_TYPE` is allocator-aware.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    explicit Expected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `args`.
    /// If this `Expected_Base` is allocator-aware, the currently installed
    /// default allocator is used to supply memory.
    template <class... t_ARGS>
    explicit Expected_Base(unexpect_t,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `args`.
    /// If this `Expected_Base` is allocator-aware, the specified
    /// `allocator` is used to supply memory.
    template <class... t_ARGS>
    explicit Expected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `il` and
    /// `args`.  This constructor participates in overload resolution only
    /// if `t_ERROR_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    explicit Expected_Base(unexpect_t,
                           std::initializer_list<t_INIT_LIST_TYPE>      il,
                           BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create an `Expected_Base` object in the error state using the
    /// specified `allocator`, direct-initializing the contained error from
    /// the specified `il` and `args`.  This constructor participates in
    /// overload resolution only if `t_ERROR_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`, and
    /// `t_ERROR_TYPE` is allocator-aware.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    explicit Expected_Base(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Destroy this object.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    ~Expected_Base() = default;
#else  // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    ~Expected_Base() {}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS else

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs`.  This operator
    /// is defined as deleted unless `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are
    /// copy assignable and copy constructible, and at least one of them is
    /// nothrow move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base& operator=(const Expected_Base&) = delete;
    Expected_Base& operator=(const Expected_Base& rhs)
        requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
                 bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
                 BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
                 (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base& operator=(const Expected_Base& rhs);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Move-assign to this object the value of the specified `rhs`.  This
    /// operator participates in overload resolution only if `t_EXPECTED_TYPE`
    /// and `t_ERROR_TYPE` are move constructible and move assignable, and at
    /// least one of them is nothrow move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base& operator=(Expected_Base&& rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                    BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                               true) &&
                bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
                BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                       true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base& operator=(BloombergLP::bslmf::MovableRef<Expected_Base> rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
               bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                   BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                              true) &&
               bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
               BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true));
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    template <class t_ARG BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                                                            t_EXPECTED_TYPE)>
    typename bsl::enable_if<
        !bsl::is_same<Expected_Base,
                      typename bsl::remove_cvref<t_ARG>::type>::value &&
            !bsl::Unexpected_IsBslUnexpected<
                typename bsl::remove_cvref<t_ARG>::type>::value &&
            BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
            Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
            (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          const t_OTHER_ERROR_TYPE&,
                                          true) &&
            (bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 const t_OTHER_ERROR_TYPE&>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         t_OTHER_ERROR_TYPE,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          t_OTHER_ERROR_TYPE,
                                          true) &&
            (bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 t_OTHER_ERROR_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(
           BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>)
               rhs);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Destroy the currently held value or error, make this object hold a
    /// value constructed from the specified `args`, and return a reference
    /// providing modifiable access to that value.  If `t_EXPECTED_TYPE` is
    /// not allocator-aware, this method cannot throw.  If `t_EXPECTED_TYPE`
    /// is allocator-aware, it is not `noexcept`, unlike in the standard:
    /// building the value with this object's allocator can throw where the
    /// plain constructor cannot.  It then works in two steps.  First it builds
    /// the new value, before destroying anything; if that throws, this object
    /// is unchanged.  Then it commits: if this object held an error, the
    /// value is moved into place, or the error is stashed and restored if
    /// that throws; if it held a value, the new value is moved into place,
    /// or, when that move can throw, move-assigned, and a throw leaves this
    /// object holding a value in a valid but unspecified state.  This method
    /// participates in overload resolution only if `t_EXPECTED_TYPE` is
    /// nothrow constructible from `args` and, when `t_EXPECTED_TYPE` is
    /// allocator-aware, either `t_EXPECTED_TYPE` is nothrow move
    /// constructible, or `t_ERROR_TYPE` is and `t_EXPECTED_TYPE` is move
    /// assignable, so that the commit can always be completed or undone.
    /// See {Differences from (C++26) Standard}.
    template <class... t_ARGS>
    typename bsl::enable_if<
        bsl::Expected_IsNothrowConstructible<t_EXPECTED_TYPE,
                                             t_ARGS...>::value &&
            bsl::Expected_CanCommitEmplace<t_EXPECTED_TYPE,
                                           t_ERROR_TYPE>::value,
        t_EXPECTED_TYPE&>::type
    emplace(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
            !BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Destroy the currently held value or error, make this object hold a
    /// value constructed from the specified `il` and `args`, and return a
    /// reference providing modifiable access to that value.  Exceptions and
    /// `noexcept` are as for the overload above.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    typename bsl::enable_if<
        bsl::Expected_IsNothrowConstructible<
            t_EXPECTED_TYPE,
            std::initializer_list<t_INIT_LIST_TYPE>&,
            t_ARGS...>::value &&
            bsl::Expected_CanCommitEmplace<t_EXPECTED_TYPE,
                                           t_ERROR_TYPE>::value,
        t_EXPECTED_TYPE&>::type
    emplace(std::initializer_list<t_INIT_LIST_TYPE>      il,
            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
            !BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Swap the contents of this object with the specified `other`.  The
    /// behavior is undefined unless `other` and `*this` have the same
    /// allocator.
    void swap(Expected_Base& other);

    // ACCESSORS

    /// Return a copy of this object's allocator.
    BSLA_NODISCARD AllocType get_allocator() const BSLS_KEYWORD_NOEXCEPT;

    /// Return `true` if this object contains a value, and `false` if it
    /// contains an error.
    BSLA_NODISCARD bool has_value() const BSLS_KEYWORD_NOEXCEPT;

    /// Return the error contained in this object.  The behavior is undefined
    /// if `has_value()` is `true`.  Because this function has a narrow
    /// contract, it is not `noexcept`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_ERROR_TYPE&        error() &;
    BSLA_NODISCARD const t_ERROR_TYPE&  error() const&;
    BSLA_NODISCARD t_ERROR_TYPE&&       error() &&;
    BSLA_NODISCARD const t_ERROR_TYPE&& error() const&&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_ERROR_TYPE& error();
    BSLA_NODISCARD const t_ERROR_TYPE& error() const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return the value contained in this object if `has_value()` is `true`;
    /// otherwise, return `static_cast<V>(std::forward<t_TYPE>(value))`, where
    /// `V` is `t_EXPECTED_TYPE` without `volatile`.  Note that the standard
    /// returns `t_EXPECTED_TYPE`; a `volatile` return type is deprecated.
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
    value_or(t_TYPE&& value) const&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
    value_or(BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) value) const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
    BSLA_NODISCARD typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
    value_or(t_TYPE&& value) &&;
#endif

    /// Return the error contained in this object if `has_value()` is `false`;
    /// otherwise, return
    /// `static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error))`.
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_ERROR_TYPE error_or(t_TYPE&& error) const&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_ERROR_TYPE
    error_or(BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) error) const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD t_ERROR_TYPE error_or(t_TYPE&& error) &&;
#endif

    /// Return the value contained in this object.  If `has_value()` is
    /// `false`, throw a `bsl::bad_expected_access<t_ERROR_TYPE>` whose
    /// contained value is initialized from the error held by `*this`; the
    /// lvalue-qualified overloads pass that error as a `const` reference, and
    /// the rvalue-qualified ones move it.  That initialization shall be
    /// well-formed, and `t_ERROR_TYPE` shall be copyable -- the exception
    /// machinery copies the thrown object.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_EXPECTED_TYPE&        value() &;
    BSLA_NODISCARD const t_EXPECTED_TYPE&  value() const&;
    BSLA_NODISCARD t_EXPECTED_TYPE&&       value() &&;
    BSLA_NODISCARD const t_EXPECTED_TYPE&& value() const&&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_EXPECTED_TYPE& value();
    BSLA_NODISCARD const t_EXPECTED_TYPE& value() const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return a reference to the contained value.  The behavior is undefined
    /// unless `has_value()` is `true`.  Note that, unlike `value`, this method
    /// does not throw: it exists so that `expected::operator*` and
    /// `expected::operator->` -- whose contracts are narrow -- need not go
    /// through the throwing `value`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_EXPECTED_TYPE&        unchecked_value() &;
    BSLA_NODISCARD const t_EXPECTED_TYPE&  unchecked_value() const&;
    BSLA_NODISCARD t_EXPECTED_TYPE&&       unchecked_value() &&;
    BSLA_NODISCARD const t_EXPECTED_TYPE&& unchecked_value() const&&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD t_EXPECTED_TYPE& unchecked_value();
    BSLA_NODISCARD const t_EXPECTED_TYPE& unchecked_value() const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return a pointer to the value contained in this object.  The behavior
    /// is undefined unless `has_value()` is `true`.  Because this function
    /// has a narrow contract, it is not `noexcept`.
    BSLA_NODISCARD const t_EXPECTED_TYPE *operator->() const;
    BSLA_NODISCARD t_EXPECTED_TYPE       *operator->();

    /// Return a reference to the value contained in this object.  The behavior
    /// is undefined unless `has_value()` is `true`.  Because these functions
    /// have a narrow contract, they are not `noexcept`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD const t_EXPECTED_TYPE&  operator*() const&;
    BSLA_NODISCARD t_EXPECTED_TYPE&        operator*() &;
    BSLA_NODISCARD const t_EXPECTED_TYPE&& operator*() const&&;
    BSLA_NODISCARD t_EXPECTED_TYPE&&       operator*() &&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD const t_EXPECTED_TYPE& operator*() const;
    BSLA_NODISCARD t_EXPECTED_TYPE& operator*();
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
};

// ============================================================================
//           Section: Definition of Non-Allocator-Aware `Expected_Base`
// ============================================================================

#ifdef BSLSTL_EXPECTED_HAS_UNION_STORAGE
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
/// This component-private tag type selects the constructors that initialize
/// the alternative with the (template parameter) `t_INDEX` -- 0 for the
/// value, 1 for the error -- directly from the result of invoking a callable,
/// as `transform` and `transform_error` require.  Only the union storage of a
/// non-allocator-aware `bsl::expected` provides them.
template <int t_INDEX>
struct Expected_InvokeTag {
};
#endif

                  // ========================================
                  // class Expected_Base<t_EXP, t_ERR, false>
                  // ========================================

/// This component-private union provides `constexpr`-capable storage for one
/// of the two alternatives of a non-allocator-aware
/// `bsl::expected<t_TYPE, t_ERROR>`.  The active alternative -- if any -- is
/// tracked by the enclosing `Expected_Base`, which is also responsible for
/// destroying it; the union's own destructor is trivial when both `t_TYPE` and
/// `t_ERROR` are trivially destructible.  A cv-qualified `t_TYPE` is stored
/// with its qualification, so every copy, move, and observer sees it.  See
/// `Expected_ConstructValue` for how such a value begins its lifetime.

template <class t_TYPE, class t_ERROR>
union Expected_Union {
    // PUBLIC DATA
    char    d_empty;  // active when neither alternative is
    t_TYPE  d_value;
    t_ERROR d_error;

    // CREATORS

    /// Create an `Expected_Union` object with no active alternative.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Union()
    : d_empty()
    {
    }

    /// Copy or move the specified `original`.  These are trivial when the
    /// corresponding operations of both alternatives are, and deleted
    /// otherwise: the enclosing `Expected_Base` uses them only when they are
    /// trivial.  Note that they must be declared: the destructors below would
    /// otherwise suppress the move constructor, and a trivially movable
    /// alternative whose copy is deleted would leave the union with neither.
    Expected_Union(const Expected_Union& original) = default;
    Expected_Union(Expected_Union&& original)      = default;

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Expected_Union` object whose active alternative is the
    /// value, direct-initialized from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Union(
                                                 bsl::in_place_index_t<0>,
                                                 t_ARGS&&...              args)
    : d_value(std::forward<t_ARGS>(args)...)
    {
    }

    /// Create an `Expected_Union` object whose active alternative is the
    /// error, direct-initialized from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Union(
                                                 bsl::in_place_index_t<1>,
                                                 t_ARGS&&...              args)
    : d_error(std::forward<t_ARGS>(args)...)
    {
    }
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
    /// Create an `Expected_Union` object whose active alternative is the
    /// value, initialized directly from the result of invoking the specified
    /// `function` on the specified `args`.
    template <class t_FUNCTION, class... t_ARGS>
    constexpr Expected_Union(Expected_InvokeTag<0>,
                             t_FUNCTION&& function,
                             t_ARGS&&...  args)
    : d_value(std::invoke(std::forward<t_FUNCTION>(function),
                          std::forward<t_ARGS>(args)...))
    {
    }

    /// Create an `Expected_Union` object whose active alternative is the
    /// error, initialized directly from the result of invoking the specified
    /// `function` on the specified `args`.
    template <class t_FUNCTION, class... t_ARGS>
    constexpr Expected_Union(Expected_InvokeTag<1>,
                             t_FUNCTION&& function,
                             t_ARGS&&...  args)
    : d_error(std::invoke(std::forward<t_FUNCTION>(function),
                          std::forward<t_ARGS>(args)...))
    {
    }
#endif

    /// Destroy this object.  Note that the active alternative, if any, has
    /// already been destroyed by the enclosing `Expected_Base`.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_Union()
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(t_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(t_ERROR, true))
    = default;
#endif
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_Union() {}

    // MANIPULATORS

    /// Assign the specified `rhs` to this object, trivially, when the
    /// corresponding operations of both alternatives are trivial.
    Expected_Union& operator=(const Expected_Union& rhs) = default;
    Expected_Union& operator=(Expected_Union&& rhs)      = default;
};

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
/// Make the value the active alternative of the specified `storage`, which
/// has none, direct-initializing it from the specified `args`.  This builds
/// a new `Expected_Union` in place of `storage` rather than a new value in
/// place of `storage.d_value`: constant evaluation forbids beginning the
/// lifetime of a `const` object in storage that held one, so a `const` value
/// can be replaced only by replacing the union around it.  `std::expected` in
/// libc++ does the same.
template <class t_TYPE, class t_ERROR, class... t_ARGS>
BSLS_KEYWORD_CONSTEXPR_CPP20 void Expected_ConstructValue(
                                      Expected_Union<t_TYPE, t_ERROR>& storage,
                                      t_ARGS&&...                      args)
{
    Expected_DestroyAt(Expected_AddressOf(storage));
    Expected_ConstructAt(Expected_AddressOf(storage),
                         bsl::in_place_index_t<0>(),
                         std::forward<t_ARGS>(args)...);
}
#endif

/// This specialization of `Expected_Base` serves an `expected` whose value and
/// error types are both non-allocator-aware.  It stores an `Expected_Union`
/// plus a discriminant.  That is a literal type, where the `bsl::variant` the
/// allocator-aware specialization uses is not, so a non-allocator-aware
/// `bsl::expected` works in a constant expression.  Its allocator-extended
/// constructors cannot be called: nothing converts to `AllocType`, which is
/// protected besides.  Note that unrestricted unions arrived in C++11, so
/// below that the `bsl::variant` storage serves every instantiation.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
class Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>
: public Expected_AllocatorMember<false> {

  private:
    // PRIVATE TYPES
    typedef Expected_Union<t_EXPECTED_TYPE, t_ERROR_TYPE> Storage;

    // DATA
    Storage d_storage;   // the contained value or error
    bool    d_hasValue;  // `true` if the value alternative is active

    // PRIVATE MANIPULATORS

    /// Destroy the currently active alternative.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void destroyActive();

    /// Exchange the contents of this object, which holds a value, with those
    /// of the specified `other`, which holds an error.  The overload selected
    /// by `bsl::true_type` moves the error into a temporary first, and is used
    /// when `t_ERROR_TYPE`'s move cannot throw; the other moves the value.  If
    /// moving the other alternative throws, each object keeps its state and
    /// the stashed alternative is restored, but any change the throwing move
    /// made to its source remains.  Note that the C++17 implementation
    /// chooses between them with `if constexpr`, which is required rather
    /// than merely convenient: each branch needs one of the two alternatives
    /// to be move constructible.
    BSLS_KEYWORD_CONSTEXPR_CPP20 void swapMixedImp(Expected_Base& other,
                                                   bsl::true_type);
    BSLS_KEYWORD_CONSTEXPR_CPP20 void swapMixedImp(Expected_Base&  other,
                                                   bsl::false_type);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Destroy the contained error and construct the contained value from the
    /// specified `args` (`reinitValue`), or destroy the contained value and
    /// construct the contained error from `args` (`reinitError`).  If the
    /// construction of the new alternative exits via an exception, this object
    /// is left unchanged.  The behavior is undefined unless this object is
    /// currently in the other state.  See [expected.object.assign] and its
    /// exposition-only `reinit-expected`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitValue(t_ARGS&&... args);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitValueImp(
                                               bsl::integral_constant<int, 0>,
                                               t_ARGS&&...);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitValueImp(
                                               bsl::integral_constant<int, 1>,
                                               t_ARGS&&...);
    // Note that the strategy-2 overloads are `constexpr` only from C++20:
    // they contain a `try` block, which a `constexpr` function may not
    // contain before C++20.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP20 void reinitValueImp(
                                               bsl::integral_constant<int, 2>,
                                               t_ARGS&&...);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitError(t_ARGS&&... args);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitErrorImp(
                                               bsl::integral_constant<int, 0>,
                                               t_ARGS&&...);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 void reinitErrorImp(
                                               bsl::integral_constant<int, 1>,
                                               t_ARGS&&...);
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP20 void reinitErrorImp(
                                               bsl::integral_constant<int, 2>,
                                               t_ARGS&&...);
#endif

  protected:
    // PROTECTED TYPES

    /// For non-allocator-aware types, allocator-extended constructors accept
    /// but ignore the allocator argument.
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
    // allocator-extended constructors for `expected` when neither
    // `t_EXPECTED_TYPE` nor `t_ERROR_TYPE` is allocator-aware.

    // CREATORS

    /// Create an `Expected_Base` object with a value-initialized
    /// `t_EXPECTED_TYPE`.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base();

    /// Create an `Expected_Base` object with a value-initialized
    /// `t_EXPECTED_TYPE`.  The specified `allocator` is ignored.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(bsl::allocator_arg_t,
                                               AllocType            allocator);

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object.  This constructor is defined as deleted unless both
    /// `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are copy constructible, and is
    /// trivial if both are trivially copy constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(
                                                               t_EXPECTED_TYPE,
                                                               true) &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base& original)
        requires(
             bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(const Expected_Base& original);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object.  The specified `allocator` is ignored.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(bsl::allocator_arg_t,
                                               AllocType            allocator,
                                               const Expected_Base& original);

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object using move semantics.  This constructor participates
    /// in overload resolution only if both `t_EXPECTED_TYPE` and
    /// `t_ERROR_TYPE` are move constructible, and is trivial if both are
    /// trivially move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(Expected_Base&&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(
                                                               t_EXPECTED_TYPE,
                                                               true) &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(Expected_Base&& original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
        requires(
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(Expected_Base&& original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                  bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_Base` object with the value of the specified
    /// `original` object using move semantics.  The specified `allocator` is
    /// ignored.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base(bsl::allocator_arg_t,
                                               AllocType       allocator,
                                               Expected_Base&& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                       true) &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
    ;

    /// Create an `Expected_Base` object from the specified `other` expected
    /// object with potentially different value and error types.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_Base` object from the specified `other` expected
    /// object with potentially different value and error types.  The specified
    /// `allocator` is ignored.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_Base` object moved from the specified `other`
    /// expected object with potentially different value and error types.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                     expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>&& other);

    /// Create an `Expected_Base` object moved from the specified `other`
    /// expected object with potentially different value and error types.  The
    /// specified `allocator` is ignored.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                  bsl::allocator_arg_t,
                  AllocType                                          allocator,
                  expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>&& other);

    /// Create an `Expected_Base` object with the specified `value`.  This
    /// constructor does not participate in overload resolution for an
    /// `Expected_Base` argument, so that it cannot stand in for a copy or move
    /// constructor that is deleted.
    template <class t_VALUE,
              class = typename bsl::enable_if<!bsl::is_same<
                  typename bsl::remove_cvref<t_VALUE>::type,
                  Expected_Base>::value>::type>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(t_VALUE&& value);

    /// Create an `Expected_Base` object with the specified `value`.  The
    /// specified `allocator` is ignored.
    template <class t_VALUE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                t_VALUE&&            value);

    /// Create an `Expected_Base` object with the value of the specified
    /// `error` object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                  const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_Base` object with the value of the specified
    /// `error` object.  The specified `allocator` is ignored.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                  bsl::allocator_arg_t,
                                  AllocType                             alloc,
                                  const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_Base` object with the specified `error`.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

    /// Create an `Expected_Base` object with the specified `error`.  The
    /// specified `allocator` is ignored.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
        bsl::allocator_arg_t,
        AllocType                                               alloc,
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
    /// Create an `Expected_Base` object holding the alternative selected by
    /// `t_INDEX`, initialized directly from the result of invoking the
    /// specified `function` on the specified `args`.
    template <int t_INDEX, class t_FUNCTION, class... t_ARGS>
    constexpr Expected_Base(Expected_InvokeTag<t_INDEX> tag,
                            t_FUNCTION&&                function,
                            t_ARGS&&...                 args)
    : d_storage(tag,
                std::forward<t_FUNCTION>(function),
                std::forward<t_ARGS>(args)...)
    , d_hasValue(0 == t_INDEX)
    {
    }
#endif

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(bsl::in_place_t,
                                                        t_ARGS&&...     args);

    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `args`.  The
    /// specified `allocator` is ignored.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                bsl::in_place_t,
                                                t_ARGS&&...          args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `il` and
    /// `args`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                 bsl::in_place_t,
                                 std::initializer_list<t_INIT_LIST_TYPE> il,
                                 t_ARGS&&...                             args);

    /// Create an `Expected_Base` object in the value state,
    /// direct-initializing the contained value from the specified `il` and
    /// `args`.  The specified `allocator` is ignored.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType                               allocator,
                             bsl::in_place_t,
                             std::initializer_list<t_INIT_LIST_TYPE> il,
                             t_ARGS&&...                             args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(unexpect_t,
                                                        t_ARGS&&... args);

    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `args`.  The
    /// specified `allocator` is ignored.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                unexpect_t,
                                                t_ARGS&&...          args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `il` and
    /// `args`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                                 unexpect_t,
                                 std::initializer_list<t_INIT_LIST_TYPE> il,
                                 t_ARGS&&...                             args);

    /// Create an `Expected_Base` object in the error state,
    /// direct-initializing the contained error from the specified `il` and
    /// `args`.  The specified `allocator` is ignored.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType                               allocator,
                             unexpect_t,
                             std::initializer_list<t_INIT_LIST_TYPE> il,
                             t_ARGS&&...                             args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Destroy this object, destroying the contained value or error.  Note
    /// that -- unlike the allocator-aware specialization, and like
    /// `std::expected` -- this destructor is trivial when both
    /// `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are trivially destructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_Base()
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(t_EXPECTED_TYPE,
                                                           true) &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(t_ERROR_TYPE, true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_Base();
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_Base();
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs`.  This operator
    /// is defined as deleted unless `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are
    /// copy assignable and copy constructible, and at least one of them is
    /// nothrow move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_Base& operator=(const Expected_Base&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base&
    operator=(const Expected_Base& rhs)
        requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
                 bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
                 BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
                 (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base& operator=(
                                                     const Expected_Base& rhs);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Move-assign to this object the value of the specified `rhs`.  This
    /// operator participates in overload resolution only if `t_EXPECTED_TYPE`
    /// and `t_ERROR_TYPE` are move constructible and move assignable, and at
    /// least one of them is nothrow move constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base& operator=(Expected_Base&& rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                    BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                               true) &&
                bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
                BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                       true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_Base& operator=(Expected_Base&& rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
               bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                   BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                              true) &&
               bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
               BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true));
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Assign to this object the specified `rhs` value.
    template <class t_ARG BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                                                            t_EXPECTED_TYPE)>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_same<Expected_Base,
                      typename bsl::remove_cvref<t_ARG>::type>::value &&
            !bsl::Unexpected_IsBslUnexpected<
                typename bsl::remove_cvref<t_ARG>::type>::value &&
            BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
            Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
            (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(t_ARG&& rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          const t_OTHER_ERROR_TYPE&,
                                          true) &&
            (bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 const t_OTHER_ERROR_TYPE&>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         t_OTHER_ERROR_TYPE,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          t_OTHER_ERROR_TYPE,
                                          true) &&
            (bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 t_OTHER_ERROR_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        Expected_Base&>::type
    operator=(bsl::unexpected<t_OTHER_ERROR_TYPE>&& rhs);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Destroy the currently held value or error and emplace a new value
    /// constructed with the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::Expected_IsNothrowConstructible<t_EXPECTED_TYPE,
                                             t_ARGS...>::value,
        t_EXPECTED_TYPE&>::type
    emplace(t_ARGS&&... args) BSLS_KEYWORD_NOEXCEPT;

    /// Destroy the currently held value or error and emplace a new value
    /// constructed with the specified `il` and `args`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14
        typename bsl::enable_if<bsl::Expected_IsNothrowConstructible<
                                    t_EXPECTED_TYPE,
                                    std::initializer_list<t_INIT_LIST_TYPE>&,
                                    t_ARGS...>::value,
                                t_EXPECTED_TYPE&>::type
        emplace(std::initializer_list<t_INIT_LIST_TYPE> il,
                t_ARGS&&...args) BSLS_KEYWORD_NOEXCEPT;
#endif

    /// Exchange the value of this object with that of the specified `other`
    /// object.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void swap(Expected_Base& other);

    // ACCESSORS

    /// Return `true` if this object contains a value, and `false` if it
    /// contains an error.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 bool
    has_value() const BSLS_KEYWORD_NOEXCEPT;

    /// Return the error contained in this object.  The behavior is undefined
    /// if `has_value()` is `true`.  Because this function has a narrow
    /// contract, it is not `noexcept`.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE& error() &;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&
                                                               error() const&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&& error() &&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&&
    error() const&&;

    /// Return the value contained in this object if `has_value()` is `true`;
    /// otherwise, return `static_cast<V>(std::forward<t_TYPE>(value))`, where
    /// `V` is `t_EXPECTED_TYPE` without `volatile`.  Note that the standard
    /// returns `t_EXPECTED_TYPE`; a `volatile` return type is deprecated.
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14
    typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
    value_or(t_TYPE&& value) const&;
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14
    typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
    value_or(t_TYPE&& value) &&;

    /// Return the error contained in this object if `has_value()` is `false`;
    /// otherwise, return
    /// `static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error))`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                                                        t_TYPE&& error) const&;
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                                                            t_TYPE&& error) &&;
#else  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                                                         t_TYPE&& error) const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return the value contained in this object.  If `has_value()` is
    /// `false`, throw a `bsl::bad_expected_access<t_ERROR_TYPE>` whose
    /// contained value is initialized from the error held by `*this`; the
    /// lvalue-qualified overloads pass that error as a `const` reference, and
    /// the rvalue-qualified ones move it.  That initialization shall be
    /// well-formed, and `t_ERROR_TYPE` shall be copyable -- the exception
    /// machinery copies the thrown object.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE& value() &;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&
    value() const&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&& value() &&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&&
    value() const&&;

    /// Return a reference to the contained value.  The behavior is undefined
    /// unless `has_value()` is `true`.  Note that, unlike `value`, this method
    /// does not throw: it exists so that `expected::operator*` and
    /// `expected::operator->` -- whose contracts are narrow -- need not go
    /// through the throwing `value`.
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE& unchecked_value() &;
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&
    unchecked_value() const&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&&
    unchecked_value() &&;
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&&
    unchecked_value() const&&;

    /// Return a pointer to the value contained in this object.  The behavior
    /// is undefined unless `has_value()` is `true`.  Because this function
    /// has a narrow contract, it is not `noexcept`.
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE *operator->() const;
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE *operator->();

    /// Return a reference to the value contained in this object.  The behavior
    /// is undefined unless `has_value()` is `true`.  Because these functions
    /// have a narrow contract, they are not `noexcept`.
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE& operator*() const&;
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE& operator*() &;
    BSLA_NODISCARD
    BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&& operator*() const&&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&&
    operator*() &&;
};

// ============================================================================
//               Section: Definition of Void `Expected_Base`
// ============================================================================

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
                      // =================================
                      // class Expected_ErrorUnionStorage
                      // =================================

/// This component-private class template is the error storage of a
/// `bsl::expected<void, t_ERROR>` whose error type is not allocator-aware,
/// from C++17.  It is an `Expected_Union` plus a flag, and offers exactly the
/// part of the `bsl::optional` interface that `Expected_VoidBase` uses.
/// Unlike `bsl::optional`, it can initialize its error directly from the
/// result of a call, as `transform_error` requires: nothing is moved, and the
/// result need not be movable.  In C++20 its copy and move constructors and
/// its destructor are trivial when those of `t_ERROR` are.
template <class t_ERROR>
class Expected_ErrorUnionStorage {
    // PRIVATE TYPES
    typedef Expected_Union<char, t_ERROR> Union;

    // DATA
    Union d_union;     // the error, if `d_hasError`
    bool  d_hasError;  // `true` if the error is active

  public:
    // CREATORS

    /// Create an `Expected_ErrorUnionStorage` object holding no error.
    constexpr Expected_ErrorUnionStorage() noexcept
    : d_union()
    , d_hasError(false)
    {
    }

    /// Create an `Expected_ErrorUnionStorage` object holding an error
    /// direct-initialized from the specified `args`.
    template <class... t_ARGS>
    constexpr explicit Expected_ErrorUnionStorage(bsl::in_place_t,
                                                  t_ARGS&&... args)
    : d_union(bsl::in_place_index_t<1>(), std::forward<t_ARGS>(args)...)
    , d_hasError(true)
    {
    }

    /// Create an `Expected_ErrorUnionStorage` object holding an error
    /// initialized directly from the result of invoking the specified
    /// `function` on the specified `args`.
    template <class t_FUNCTION, class... t_ARGS>
    constexpr Expected_ErrorUnionStorage(Expected_InvokeTag<1> tag,
                                         t_FUNCTION&&          function,
                                         t_ARGS&&...           args)
    : d_union(tag,
              std::forward<t_FUNCTION>(function),
              std::forward<t_ARGS>(args)...)
    , d_hasError(true)
    {
    }

    /// Create an `Expected_ErrorUnionStorage` object holding a copy of the
    /// error, if any, of the specified `original`.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    constexpr Expected_ErrorUnionStorage(const Expected_ErrorUnionStorage&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR,
                                                                 true))
    = default;
#endif
    constexpr Expected_ErrorUnionStorage(
                                    const Expected_ErrorUnionStorage& original)
    : d_union()
    , d_hasError(original.d_hasError)
    {
        if (d_hasError) {
            Expected_ConstructAt(Expected_AddressOf(d_union.d_error),
                                 original.d_union.d_error);
        }
    }

    /// Create an `Expected_ErrorUnionStorage` object holding the error, if
    /// any, moved from the specified `original`.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    constexpr Expected_ErrorUnionStorage(Expected_ErrorUnionStorage&&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR,
                                                                 true))
    = default;
#endif
    constexpr Expected_ErrorUnionStorage(
                                         Expected_ErrorUnionStorage&& original)
                  noexcept(bsl::is_nothrow_move_constructible<t_ERROR>::value)
    : d_union()
    , d_hasError(original.d_hasError)
    {
        if (d_hasError) {
            Expected_ConstructAt(Expected_AddressOf(d_union.d_error),
                                 std::move(original.d_union.d_error));
        }
    }

    /// Destroy this object.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    constexpr ~Expected_ErrorUnionStorage()
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE(t_ERROR, true))
    = default;
#endif
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_ErrorUnionStorage() { reset(); }

    // MANIPULATORS

    /// Assign to this object the error, if any, of the specified `rhs`, and
    /// return a reference providing modifiable access to this object.
    constexpr Expected_ErrorUnionStorage& operator=(
                                         const Expected_ErrorUnionStorage& rhs)
    {
        if (rhs.d_hasError) {
            if (d_hasError) {
                d_union.d_error = rhs.d_union.d_error;
            }
            else {
                emplace(rhs.d_union.d_error);
            }
        }
        else {
            reset();
        }
        return *this;
    }

    /// Move-assign to this object the error, if any, of the specified `rhs`,
    /// and return a reference providing modifiable access to this object.
    constexpr Expected_ErrorUnionStorage& operator=(
                                         Expected_ErrorUnionStorage&& rhs)
        noexcept(bsl::is_nothrow_move_constructible<t_ERROR>::value &&
                 std::is_nothrow_move_assignable<t_ERROR>::value)
    {
        if (rhs.d_hasError) {
            if (d_hasError) {
                d_union.d_error = std::move(rhs.d_union.d_error);
            }
            else {
                emplace(std::move(rhs.d_union.d_error));
            }
        }
        else {
            reset();
        }
        return *this;
    }

    /// Destroy the error, if any, and create one direct-initialized from the
    /// specified `args`.  Return a reference providing modifiable access to
    /// the new error.  If the construction throws, this object holds no
    /// error.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP20 t_ERROR& emplace(t_ARGS&&... args)
    {
        reset();
        Expected_ConstructAt(Expected_AddressOf(d_union.d_error),
                             std::forward<t_ARGS>(args)...);
        d_hasError = true;
        return d_union.d_error;
    }

    /// Destroy the error, if any.
    BSLS_KEYWORD_CONSTEXPR_CPP20 void reset() noexcept
    {
        if (d_hasError) {
            Expected_DestroyAt(Expected_AddressOf(d_union.d_error));
            d_hasError = false;
        }
    }

    /// Exchange the errors, if any, of this object and the specified
    /// `other`, as `bsl::optional::swap` does.
    BSLS_KEYWORD_CONSTEXPR_CPP20 void swap(Expected_ErrorUnionStorage& other)
    {
        if (d_hasError && other.d_hasError) {
            using std::swap;
            swap(d_union.d_error, other.d_union.d_error);
        }
        else if (d_hasError) {
            other.emplace(std::move(d_union.d_error));
            reset();
        }
        else if (other.d_hasError) {
            emplace(std::move(other.d_union.d_error));
            other.reset();
        }
    }

    /// Return a reference to the error.  The behavior is undefined unless
    /// this object holds one.
    constexpr t_ERROR&        operator*() & { return d_union.d_error; }
    constexpr t_ERROR&&       operator*() &&
    {
        return std::move(d_union.d_error);
    }

    // ACCESSORS

    /// Return `true` if this object holds an error, and `false` otherwise.
    constexpr bool has_value() const noexcept { return d_hasError; }

    /// Return a reference to the error.  The behavior is undefined unless
    /// this object holds one.
    constexpr const t_ERROR&  operator*() const& { return d_union.d_error; }
    constexpr const t_ERROR&& operator*() const&&
    {
        return std::move(d_union.d_error);
    }
};
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

#endif  // BSLSTL_EXPECTED_HAS_UNION_STORAGE

                          // =======================
                          // class Expected_VoidBase
                          // =======================

/// This component-private class template is the base class of a
/// `bsl::expected` whose *value type is `void`*.  There is no value to store,
/// so it holds a `bsl::optional<t_ERROR_TYPE>` -- engaged in the error state,
/// disengaged in the value state -- rather than a `bsl::variant`.  From C++17
/// a non-allocator-aware error is held instead in an
/// `Expected_ErrorUnionStorage`, which behaves the same way but can also
/// initialize the error directly from a call, for `transform_error`.  It
/// provides no `operator->`, `value_or`, or non-`void`-returning `operator*`
/// or `value()`: there is nothing for them to return.  Note that an
/// engaged/disengaged `optional`, rather than a `t_ERROR_TYPE` member plus a
/// `bool`, is what lets `t_ERROR_TYPE` not be default constructible -- as in
/// the standard -- and destroys the contained error as soon as the object
/// reaches the value state.  When `t_ERROR_TYPE` is not allocator-aware, the
/// allocator-extended constructors cannot be called: nothing converts to
/// `AllocType`.
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
class Expected_VoidBase : public Expected_AllocatorMember<t_USES_BSLMA> {

  private:
    // PRIVATE TYPES
    typedef bsl::optional<t_ERROR_TYPE> ErrorOptional;

#if defined(BSLSTL_EXPECTED_HAS_UNION_STORAGE) &&                            \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY)
    // A non-allocator-aware error is held in a union, which `transform_error`
    // can initialize directly from a call; see `Expected_ErrorUnionStorage`.
    typedef Expected_ErrorUnionStorage<t_ERROR_TYPE> PlainStorage;
#else
    typedef ErrorOptional                            PlainStorage;
#endif

    typedef typename bsl::conditional<
                      t_USES_BSLMA,
                      ErrorOptional,
                      Expected_AllocatorIgnoringStorage<PlainStorage> >::type
                                                                  ErrorStorage;

    // DATA
    ErrorStorage d_errorProxy;  // the contained error, in the error state

  public:
    // TYPES

    /// The allocator type, for an allocator-aware instantiation, and
    /// otherwise a type that no allocator converts to.
    typedef typename Expected_AllocType<t_USES_BSLMA>::type AllocType;

    // CREATORS

    /// Create an `Expected_VoidBase` object in the value state.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase() BSLS_KEYWORD_NOEXCEPT;

#if defined(BSLSTL_EXPECTED_HAS_UNION_STORAGE) &&                            \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY)
    /// Create an `Expected_VoidBase` object in the error state, the error
    /// initialized directly from the result of invoking the specified
    /// `function` on the specified `args`.  Only a non-allocator-aware
    /// `t_ERROR_TYPE` supports this.
    template <class t_FUNCTION, class... t_ARGS>
    constexpr Expected_VoidBase(Expected_InvokeTag<1> tag,
                                t_FUNCTION&&          function,
                                t_ARGS&&...           args)
    : d_errorProxy(tag,
                   std::forward<t_FUNCTION>(function),
                   std::forward<t_ARGS>(args)...)
    {
    }
#endif

    /// Create an `Expected_VoidBase` object in the value state.  Use the
    /// specified `allocator` to supply memory.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase(bsl::allocator_arg_t,
                                               AllocType allocator);

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `original` object.  This constructor is defined as deleted unless
    /// `t_ERROR_TYPE` is copy constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase(const Expected_VoidBase&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase(const Expected_VoidBase&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase(const Expected_VoidBase& original)
        requires(bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
                 !BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                  true));
#else   // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase(const Expected_VoidBase& original);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `original` object.  Use the specified `allocator` to supply memory.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase(bsl::allocator_arg_t,
                  AllocType            allocator,
                  const Expected_VoidBase& original);

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `original` object using move semantics.  In C++20 this constructor
    /// participates in overload resolution only if `t_ERROR_TYPE` is move
    /// constructible, and is trivial if `t_ERROR_TYPE`'s is.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase(Expected_VoidBase&&)
        requires(BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase(Expected_VoidBase&& original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_nothrow_move_constructible<
                                                         t_ERROR_TYPE>::value)
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                 !BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                  true));
#else   // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase(BloombergLP::bslmf::MovableRef<
                                                   Expected_VoidBase> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_nothrow_move_constructible<
                                                         t_ERROR_TYPE>::value);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `original` object using move semantics.  Use the specified `allocator`
    /// to supply memory.
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase(bsl::allocator_arg_t,
                  AllocType            allocator,
                  BloombergLP::bslmf::MovableRef<Expected_VoidBase> original);

    /// Create an `Expected_VoidBase` object from the specified `other`
    /// expected object with a potentially different error type.  The
    /// (template parameter) `t_OTHER_TYPE` must be `void`, possibly
    /// cv-qualified.
    template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(
                      const expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_VoidBase` object from the specified `other`
    /// expected object with a potentially different error type.  Use the
    /// specified `allocator` to supply memory.  The (template parameter)
    /// `t_OTHER_TYPE` must be `void`, possibly cv-qualified.
    template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(
            bsl::allocator_arg_t,
            AllocType                                         allocator,
            const expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE>& other);

    /// Create an `Expected_VoidBase` object moved from the specified `other`
    /// expected object with a potentially different error type.  The
    /// (template parameter) `t_OTHER_TYPE` must be `void`, possibly
    /// cv-qualified.
    template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(
                           BloombergLP::bslmf::MovableRef<
                               expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE> >
                               other);

    /// Create an `Expected_VoidBase` object moved from the specified `other`
    /// expected object with a potentially different error type.  Use the
    /// specified `allocator` to supply memory.  The (template parameter)
    /// `t_OTHER_TYPE` must be `void`, possibly cv-qualified.
    template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(
                           bsl::allocator_arg_t,
                           AllocType allocator,
                           BloombergLP::bslmf::MovableRef<
                               expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE> >
                               other);

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `error` object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(
                                  const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_VoidBase` object with the value of the specified
    /// `error` object.  Use the specified `allocator` to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(bsl::allocator_arg_t,
                           AllocType                             allocator,
                           const unexpected<t_OTHER_ERROR_TYPE>& error);

    /// Create an `Expected_VoidBase` object with the specified `error`.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(
            BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

    /// Create an `Expected_VoidBase` object with the specified `error`.  Use
    /// the specified `allocator` to supply memory.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(
        bsl::allocator_arg_t,
        AllocType                                               allocator,
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error);

    /// Create an `Expected_VoidBase` object in the value state.
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(bsl::in_place_t);

    /// Create an `Expected_VoidBase` object in the value state.  Use the
    /// specified `allocator` to supply memory.
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(bsl::allocator_arg_t,
                           AllocType            allocator,
                           bsl::in_place_t);

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `Expected_VoidBase` object in the error state,
    /// direct-initializing the contained error from the specified `args`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(unexpect_t,
        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args);

    /// Create an `Expected_VoidBase` object in the error state,
    /// direct-initializing the contained error from the specified `args`.  Use
    /// the specified `allocator` to supply memory.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(bsl::allocator_arg_t,
                           AllocType            allocator,
                           unexpect_t,
        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)...          args);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `Expected_VoidBase` object in the error state,
    /// direct-initializing the contained error from the specified `il` and
    /// `args`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit Expected_VoidBase(unexpect_t,
                           std::initializer_list<t_INIT_LIST_TYPE> il,
                           BSLS_COMPILERFEATURES_FORWARD_REF(
                                  t_ARGS)...                             args);

    /// Create an `Expected_VoidBase` object in the error state,
    /// direct-initializing the contained error from the specified `il` and
    /// `args`.  Use the specified `allocator` to supply memory.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    explicit Expected_VoidBase(bsl::allocator_arg_t,
                           AllocType                               allocator,
                           unexpect_t,
                           std::initializer_list<t_INIT_LIST_TYPE> il,
                           BSLS_COMPILERFEATURES_FORWARD_REF(
                                  t_ARGS)...                             args);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

    /// Destroy this object.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_VoidBase() = default;
#else   // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~Expected_VoidBase() {}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS else

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs`.  This operator
    /// is defined as deleted unless `t_ERROR_TYPE` is copy assignable and copy
    /// constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase& operator=(
                                            const Expected_VoidBase&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase& operator=(
                                                  const Expected_VoidBase& rhs)
        requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 bsl::is_copy_constructible<t_ERROR_TYPE>::value);
#else   // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase& operator=(
                                                 const Expected_VoidBase& rhs);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Move-assign to this object the value of the specified `rhs`.  This
    /// operator participates in overload resolution only if `t_ERROR_TYPE`
    /// is move constructible and move assignable.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14
    Expected_VoidBase& operator=(Expected_VoidBase&& rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_nothrow_move_constructible<
                                                        t_ERROR_TYPE>::value &&
                 BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(
                                                          t_ERROR_TYPE, true))
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true));
#else   // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 Expected_VoidBase& operator=(
                         BloombergLP::bslmf::MovableRef<Expected_VoidBase> rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_nothrow_move_constructible<
                                                        t_ERROR_TYPE>::value &&
                 BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE,
                                                            true));
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&, true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&, const t_OTHER_ERROR_TYPE&,
                                      true),
        Expected_VoidBase&>::type
    operator=(
       const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE, t_OTHER_ERROR_TYPE,
                                         true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&, t_OTHER_ERROR_TYPE, true),
        Expected_VoidBase&>::type
    operator=(
             BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>) rhs);

    /// If `has_value()` is `false`, destroy the error and transition to the
    /// value state.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void emplace() BSLS_KEYWORD_NOEXCEPT;

    /// Exchange the value of this object with that of the specified `other`
    /// object.  The behavior is undefined unless `other` and `*this` have the
    /// same allocator.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void swap(Expected_VoidBase& other);

    // ACCESSORS

    /// Return the allocator used by this object to supply memory.  Note that
    /// this method can be called only for an allocator-aware instantiation.
    BSLA_NODISCARD AllocType get_allocator() const BSLS_KEYWORD_NOEXCEPT;

    /// Return `true` if this object contains a value, and `false` if it
    /// contains an error.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 bool has_value(
        ) const BSLS_KEYWORD_NOEXCEPT;

    /// Do nothing.  The behavior is undefined unless `has_value()` is `true`.
    /// This function exists, as in the standard, so that generic code can
    /// dereference an `expected` with a `void` value type.  Because this
    /// function has a narrow contract, it is not `noexcept`.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void operator*() const;

    /// Return the error contained in this object.  The behavior is undefined
    /// if `has_value()` is `true`.  Because this function has a narrow
    /// contract, it is not `noexcept`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&
                                                            error() &;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&
                                                            error() const&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&&
                                                            error() &&;
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&&
                                                            error() const&&;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&
                                                            error();
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&
                                                            error() const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return the error contained in this object if `has_value()` is `false`;
    /// otherwise, return
    /// `static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error))`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                                                        t_TYPE&& error) const&;
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                                                            t_TYPE&& error) &&;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    template <class t_TYPE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE error_or(
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) error) const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Do nothing if `has_value()` is `true`; otherwise, throw a
    /// `bsl::bad_expected_access<t_ERROR_TYPE>` exception whose contained
    /// value is initialized from the error value held by `*this`.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 void value() const&;
    BSLS_KEYWORD_CONSTEXPR_CPP14 void value() &&;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 void value() const;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else
};

#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
/// This component-private trait is `true` if an alternative of the (template
/// parameter) `t_TYPE` can be built in place from `t_ARGS...`.  When `t_TYPE`
/// is `void`, possibly cv-qualified, that is only from no arguments.  It
/// constrains the `in_place` and `unexpect` constructors of `bsl::expected`,
/// in C++20 and later.
template <class t_TYPE, class... t_ARGS>
struct Expected_InPlaceConstructible
: bsl::integral_constant<bool,
                         std::is_void<t_TYPE>::value
                             ? 0 == sizeof...(t_ARGS)
                             : std::is_constructible<t_TYPE,
                                                     t_ARGS...>::value> {
};
#endif

                          // ========================
                          // struct Expected_BaseType
                          // ========================

/// This component-private metafunction provides, as `type`, the base class
/// of `bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>`: `Expected_VoidBase` when
/// `t_EXPECTED_TYPE` is `void`, possibly cv-qualified, and `Expected_Base`
/// otherwise.
template <class t_EXPECTED_TYPE,
          class t_ERROR_TYPE,
          bool  t_IS_VOID = bsl::is_void<t_EXPECTED_TYPE>::value>
struct Expected_BaseType {
    typedef Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE> type;
};

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
struct Expected_BaseType<t_EXPECTED_TYPE, t_ERROR_TYPE, true> {
    typedef Expected_VoidBase<
        t_ERROR_TYPE,
        BloombergLP::bslma::UsesBslmaAllocator<t_ERROR_TYPE>::value>
        type;
};

                               // ==============
                               // class expected
                               // ==============

/// This class template is the STL-compliant `expected` type.  It holds either
/// a value of type `t_EXPECTED_TYPE` or an error of type `t_ERROR_TYPE`, never
/// both and never neither, and its accessors report which and return it.
/// Think of it as a `bsl::optional` that says *why* it is empty.  It is
/// allocator-aware exactly when `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is, and
/// then every constructor has an allocator-extended counterpart naming the
/// allocator that supplies memory for whichever alternative the object holds,
/// for as long as it holds it.  Note that the `bsl::expected` object itself
/// never allocates: its footprint is large enough for either alternative.
/// `t_EXPECTED_TYPE` must be `void` or a non-array object type, possibly
/// cv-qualified, whose unqualified type is not `bsl::in_place_t`,
/// `bsl::unexpect_t`, or a specialization of `bsl::unexpected`.
/// `t_ERROR_TYPE` must be a non-array object type that is not cv-qualified
/// and not a specialization of `bsl::unexpected`.  If `t_EXPECTED_TYPE` is
/// `void`, possibly cv-qualified, the standard-required
/// `expected<void, t_ERROR_TYPE>` specialization provides -- as in the
/// standard -- only the `const&`- and `&&`-qualified `value()` overloads,
/// both returning `void`, and a `const` `operator*` returning `void`.  See
/// {Differences from (C++26) Standard} in the component-level documentation
/// above.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
class expected
: public Expected_BaseType<t_EXPECTED_TYPE, t_ERROR_TYPE>::type {
  private:
    // PRIVATE TYPES
    typedef typename Expected_BaseType<t_EXPECTED_TYPE, t_ERROR_TYPE>::type
                                                                          Base;

    // As in the standard, the value type may be cv-qualified, but its
    // unqualified type may not be `in_place_t`, `unexpect_t`, or a
    // specialization of `unexpected`.
    BSLMF_ASSERT(!bsl::is_array<t_EXPECTED_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_function<t_EXPECTED_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_reference<t_EXPECTED_TYPE>::value);
    BSLMF_ASSERT(!(bsl::is_same<typename bsl::remove_cv<t_EXPECTED_TYPE>::type,
                                bsl::in_place_t>::value));
    BSLMF_ASSERT(!(bsl::is_same<typename bsl::remove_cv<t_EXPECTED_TYPE>::type,
                                unexpect_t>::value));
    BSLMF_ASSERT(!(bsl::Unexpected_IsBslUnexpected<
                    typename bsl::remove_cv<t_EXPECTED_TYPE>::type>::value));

    BSLMF_ASSERT(!bsl::is_array<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_const<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_function<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_reference<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_void<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!bsl::is_volatile<t_ERROR_TYPE>::value);
    BSLMF_ASSERT(!(bsl::Unexpected_IsBslUnexpected<t_ERROR_TYPE>::value));

    enum {
        k_USES_BSLMA =
              BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value ||
              BloombergLP::bslma::UsesBslmaAllocator<t_ERROR_TYPE>::value
      };

    // A `void` value type satisfies none of the type traits below, yet
    // `expected<void, E>` is still copyable, movable, and assignable if `E`
    // is; these constants supply the vacuously-true answer for `void` so that
    // the constraints on the special member functions can be written once.
    static const bool k_VALUE_IS_COPY_CONSTRUCTIBLE =
                            bsl::is_void<t_EXPECTED_TYPE>::value ||
                            bsl::is_copy_constructible<t_EXPECTED_TYPE>::value;

    static const bool k_VALUE_IS_MOVE_CONSTRUCTIBLE =
                  bsl::is_void<t_EXPECTED_TYPE>::value ||
                  BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true);

    static const bool k_VALUE_IS_TRIVIALLY_COPY_CONSTRUCTIBLE =
        bsl::is_void<t_EXPECTED_TYPE>::value ||
        BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_EXPECTED_TYPE, true);

    static const bool k_VALUE_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE =
        bsl::is_void<t_EXPECTED_TYPE>::value ||
        BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true);

    static const bool k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE =
                    bsl::is_void<t_EXPECTED_TYPE>::value ||
                    bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value;

    static const bool k_VALUE_IS_NOTHROW_MOVE_ASSIGNABLE =
             bsl::is_void<t_EXPECTED_TYPE>::value ||
             BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true);

  public:
    // TYPES
    typedef t_EXPECTED_TYPE          value_type;
    typedef t_ERROR_TYPE             error_type;
    typedef unexpected<t_ERROR_TYPE> unexpected_type;

    /// The parameter type of the allocator-extended members below.  This is
    /// `bsl::allocator<>` for an allocator-aware instantiation and an unusable
    /// placeholder otherwise, so that those members cannot be called.  It is
    /// deliberately *not* named `allocator_type`: that member is inherited
    /// from `Expected_AllocatorMember`, and so exists only when this type
    /// really is allocator-aware.
    typedef typename Base::AllocType AllocType;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_ALIAS_TEMPLATES
    /// An `expected` with the same error type and the specified
    /// `t_OTHER_EXPECTED_TYPE` value type.  Note that C++03 has no alias
    /// template, so this member is absent there.
    template <class t_OTHER_EXPECTED_TYPE>
    using rebind = expected<t_OTHER_EXPECTED_TYPE, error_type>;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_ALIAS_TEMPLATES

    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION_IF(expected,
                                      BloombergLP::bslma::UsesBslmaAllocator,
                                      k_USES_BSLMA);
    BSLMF_NESTED_TRAIT_DECLARATION_IF(expected,
                                      BloombergLP::bslmf::UsesAllocatorArgT,
                                      k_USES_BSLMA);

    // CREATORS

    // Note that where a member below is described as *deleted*, or as
    // *participating in overload resolution* only under some condition, that
    // holds in C++20 and later.  Before C++20 it is declared unconditionally
    // and the condition goes unchecked, so a trait may answer `true` where a
    // C++20 build answers `false`, and a misuse is an error from inside the
    // implementation rather than a clean overload-resolution failure.  See
    // {Pre-C++20 Differences}.

    /// Create an `expected` object with a value-initialized `t_EXPECTED_TYPE`.
    /// This constructor participates in overload resolution only if
    /// `t_EXPECTED_TYPE` is default constructible.  Note that if
    /// `t_EXPECTED_TYPE` is allocator-aware, the contained value is
    /// constructed with the currently installed default allocator.  If
    /// `t_EXPECTED_TYPE` is `void`, this constructor is `noexcept`, as in
    /// the standard.
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected()
      BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_void<t_EXPECTED_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(bsl::is_void<t_EXPECTED_TYPE>::value ||
                 BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                          true))
#endif
    ;

    /// Create an `expected` object with a value-initialized `t_EXPECTED_TYPE`
    /// using the specified `allocator`.  This constructor participates in
    /// overload resolution only if `t_EXPECTED_TYPE` is default constructible
    /// and either `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(bsl::allocator_arg_t,
                                          AllocType allocator)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(bsl::is_void<t_EXPECTED_TYPE>::value ||
                 BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                          true))
#endif
    ;

    /// Create an `expected` object with the value of the specified `original`
    /// object.  This constructor is defined as deleted unless both
    /// `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are copy constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(const expected&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(const expected&)
        requires(k_VALUE_IS_TRIVIALLY_COPY_CONSTRUCTIBLE &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(const expected& original)
        requires(
                k_VALUE_IS_COPY_CONSTRUCTIBLE &&
                bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
                !(k_VALUE_IS_TRIVIALLY_COPY_CONSTRUCTIBLE &&
                  BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                  true)));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(const expected& original);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `expected` object with the value of the specified `original`
    /// object using move semantics.  This constructor participates in overload
    /// resolution only if both `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are move
    /// constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(expected&&)
        requires(k_VALUE_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE &&
                 BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                 true))
    = default;
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(expected&& original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
        requires(
                k_VALUE_IS_MOVE_CONSTRUCTIBLE &&
                BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                !(k_VALUE_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE &&
                  BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                                  true)));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14
    expected(BloombergLP::bslmf::MovableRef<expected> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                  k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Create an `expected` object with the value of the specified `original`
    /// object using the specified `allocator`.  This constructor participates
    /// in overload resolution only if both `t_EXPECTED_TYPE` and
    /// `t_ERROR_TYPE` are copy constructible and either `t_EXPECTED_TYPE` or
    /// `t_ERROR_TYPE` is allocator-aware.
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(bsl::allocator_arg_t,
                                          AllocType       allocator,
                                          const expected& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(k_VALUE_IS_COPY_CONSTRUCTIBLE &&
                 bsl::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
    ;

    /// Create an `expected` object with the value of the specified `original`
    /// object using move semantics and the specified `allocator`.  This
    /// constructor participates in overload resolution only if both
    /// `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are move constructible and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(bsl::allocator_arg_t,
                                          AllocType  allocator,
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                          expected&& original)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                          BloombergLP::bslmf::MovableRef<
                                              expected> original)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(k_VALUE_IS_MOVE_CONSTRUCTIBLE &&
                 BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
    ;

    /// Create an `expected` object from the specified `other` expected object
    /// with potentially different value and error types.  If
    /// `other.has_value()`, the contained value is direct-initialized from
    /// `*other`.  Otherwise, the contained error is direct-initialized from
    /// `other.error()`.  This constructor participates in overload resolution
    /// only if `t_EXPECTED_TYPE` is constructible from `const
    /// t_OTHER_VALUE_TYPE&` and `t_ERROR_TYPE` is constructible from `const
    /// t_OTHER_ERROR_TYPE&`.  This constructor is explicit if either
    /// conversion is explicit.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    expected(const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
                     BloombergLP::bslstl::Expected_ExpNoSuchType(0),
                 BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED(
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&));                   // IMPLICIT

    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
                 BloombergLP::bslstl::Expected_ExpNoSuchType(0),
             BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&));

    /// Create an `expected` object from the specified `other` expected object
    /// with potentially different value and error types, using the specified
    /// `allocator`.  If `other.has_value()`, the contained value is
    /// direct-initialized from `*other`.  Otherwise, the contained error is
    /// direct-initialized from `other.error()`.  This constructor participates
    /// in overload resolution only if `t_EXPECTED_TYPE` is constructible from
    /// `const t_OTHER_VALUE_TYPE&` and `t_ERROR_TYPE` is constructible from
    /// `const t_OTHER_ERROR_TYPE&`, and either `t_EXPECTED_TYPE` or
    /// `t_ERROR_TYPE` is allocator-aware.  This constructor is explicit if
    /// either conversion is explicit.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    expected(bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
                     BloombergLP::bslstl::Expected_ExpNoSuchType(0),
                 BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED(
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&));                   // IMPLICIT

    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
                 BloombergLP::bslstl::Expected_ExpNoSuchType(0),
             BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&));

    /// Create an `expected` object from the specified `other` expected object
    /// with potentially different value and error types, using move semantics.
    /// If `other.has_value()`, the contained value is direct-initialized from
    /// `std::move(*other)`.  Otherwise, the contained error is
    /// direct-initialized from `std::move(other.error())`.  This constructor
    /// participates in overload resolution only if `t_EXPECTED_TYPE` is
    /// constructible from `t_OTHER_VALUE_TYPE` and `t_ERROR_TYPE` is
    /// constructible from `t_OTHER_ERROR_TYPE`.  This constructor is explicit
    /// if either conversion is explicit.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
           BSLMF_MOVABLEREF_DEDUCE(
               expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
           typename bsl::enable_if<
               bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                    t_ERROR_TYPE,
                                                    t_OTHER_VALUE_TYPE,
                                                    t_OTHER_ERROR_TYPE>::value,
               BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
               BloombergLP::bslstl::Expected_ExpNoSuchType(0),
           BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED(
               t_EXPECTED_TYPE,
               t_ERROR_TYPE,
               t_OTHER_VALUE_TYPE,
               t_OTHER_ERROR_TYPE));                                // IMPLICIT

    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
           BSLMF_MOVABLEREF_DEDUCE(
               expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
           typename bsl::enable_if<
               bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                    t_ERROR_TYPE,
                                                    t_OTHER_VALUE_TYPE,
                                                    t_OTHER_ERROR_TYPE>::value,
               BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
               BloombergLP::bslstl::Expected_ExpNoSuchType(0),
           BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
               t_EXPECTED_TYPE,
               t_ERROR_TYPE,
               t_OTHER_VALUE_TYPE,
               t_OTHER_ERROR_TYPE));

    /// Create an `expected` object from the specified `other` expected object
    /// with potentially different value and error types, using move semantics
    /// and the specified `allocator`.  If `other.has_value()`, the contained
    /// value is direct-initialized from `std::move(*other)`.  Otherwise, the
    /// contained error is direct-initialized from `std::move(other.error())`.
    /// This constructor participates in overload resolution only if
    /// `t_EXPECTED_TYPE` is constructible from `t_OTHER_VALUE_TYPE` and
    /// `t_ERROR_TYPE` is constructible from `t_OTHER_ERROR_TYPE` and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.  This
    /// constructor is explicit if either conversion is explicit.
    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
           bsl::allocator_arg_t,
           AllocType allocator,
           BSLMF_MOVABLEREF_DEDUCE(
               expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
           typename bsl::enable_if<
               bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                    t_ERROR_TYPE,
                                                    t_OTHER_VALUE_TYPE,
                                                    t_OTHER_ERROR_TYPE>::value,
               BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
               BloombergLP::bslstl::Expected_ExpNoSuchType(0),
           BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED(
               t_EXPECTED_TYPE,
               t_ERROR_TYPE,
               t_OTHER_VALUE_TYPE,
               t_OTHER_ERROR_TYPE));                                // IMPLICIT

    template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
           bsl::allocator_arg_t,
           AllocType allocator,
           BSLMF_MOVABLEREF_DEDUCE(
               expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
           typename bsl::enable_if<
               bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                    t_ERROR_TYPE,
                                                    t_OTHER_VALUE_TYPE,
                                                    t_OTHER_ERROR_TYPE>::value,
               BloombergLP::bslstl::Expected_ExpNoSuchType>::type =
               BloombergLP::bslstl::Expected_ExpNoSuchType(0),
           BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
               t_EXPECTED_TYPE,
               t_ERROR_TYPE,
               t_OTHER_VALUE_TYPE,
               t_OTHER_ERROR_TYPE));

    /// Create an `expected` object in the value state, direct-initializing the
    /// contained value from the specified `value`.  This constructor
    /// participates in overload resolution only if `t_VALUE` is not the same
    /// as `expected`, `bsl::in_place_t`, `bsl::unexpect_t`, or a
    /// specialization of `bsl::unexpected`; `t_EXPECTED_TYPE` is constructible
    /// from `t_VALUE`; and, when `t_EXPECTED_TYPE` is `bool`, `t_VALUE` is not
    /// a specialization of `bsl::expected` (so that `expected<bool, E>` does
    /// not accidentally accept another `expected` by testing its
    /// `operator bool` instead of comparing or converting it).  This
    /// constructor is explicit if the conversion from `t_VALUE` to
    /// `t_EXPECTED_TYPE` is explicit.
    template <class t_VALUE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
          BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
          BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_VALUE),
          BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE,
                                                        t_VALUE));  // IMPLICIT

    template <class t_VALUE BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                               typename bsl::remove_cv<t_EXPECTED_TYPE>::type)>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
              BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
              BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                               t_ERROR_TYPE,
                                                               t_VALUE),
              BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE,
                                                               t_VALUE));

    /// Create an `expected` object in the value state using the specified
    /// `allocator`, direct-initializing the contained value from the specified
    /// `value`.  This constructor participates in overload resolution only if
    /// `t_VALUE` is not the same as `expected`, `bsl::in_place_t`,
    /// `bsl::unexpect_t`, or a specialization of `bsl::unexpected`, and
    /// `t_EXPECTED_TYPE` is constructible from `t_VALUE`.  For this
    /// constructor to participate in overload resolution, either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` must be allocator-aware.  This
    /// constructor is explicit if the conversion from `t_VALUE` to
    /// `t_EXPECTED_TYPE` is explicit.
    template <class t_VALUE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
          bsl::allocator_arg_t,
          AllocType                                  allocator,
          BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
          BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_VALUE),
          BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE,
                                                        t_VALUE));  // IMPLICIT

    template <class t_VALUE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
              bsl::allocator_arg_t,
              AllocType                                  allocator,
              BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
              BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                               t_ERROR_TYPE,
                                                               t_VALUE),
              BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE,
                                                               t_VALUE));

    /// Create an `expected` object in the error state, direct-initializing the
    /// contained error from the specified `error.error()`.  This constructor
    /// participates in overload resolution only if `t_ERROR_TYPE` is
    /// constructible from `const t_OTHER_ERROR_TYPE&`.  This constructor is
    /// explicit if the conversion from `const t_OTHER_ERROR_TYPE&` to
    /// `t_ERROR_TYPE` is explicit.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    expected(const unexpected<t_OTHER_ERROR_TYPE>& error,
             BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                                   const t_OTHER_ERROR_TYPE&),
             BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(
                                      t_ERROR_TYPE,
                                      const t_OTHER_ERROR_TYPE&));  // IMPLICIT

    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
              const unexpected<t_OTHER_ERROR_TYPE>& error,
              BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&),
              BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(
                  t_ERROR_TYPE,
                  const t_OTHER_ERROR_TYPE&));

    /// Create an `expected` object in the error state using the specified
    /// `allocator`, direct-initializing the contained error from the specified
    /// `error.error()`.  This constructor participates in overload resolution
    /// only if `t_ERROR_TYPE` is constructible from
    /// `const t_OTHER_ERROR_TYPE&`, and either `t_EXPECTED_TYPE` or
    /// `t_ERROR_TYPE` is allocator-aware.  This constructor is explicit if the
    /// conversion from `const t_OTHER_ERROR_TYPE&` to `t_ERROR_TYPE` is
    /// explicit.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14
    expected(bsl::allocator_arg_t,
             AllocType                             allocator,
             const unexpected<t_OTHER_ERROR_TYPE>& error,
             BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                                   const t_OTHER_ERROR_TYPE&),
             BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(
                                      t_ERROR_TYPE,
                                      const t_OTHER_ERROR_TYPE&));  // IMPLICIT

    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
              bsl::allocator_arg_t,
              AllocType                             allocator,
              const unexpected<t_OTHER_ERROR_TYPE>& error,
              BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&),
              BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(
                  t_ERROR_TYPE,
                  const t_OTHER_ERROR_TYPE&));

    /// Create an `expected` object in the error state, direct-initializing the
    /// contained error from `std::move(error.error())`.  This constructor
    /// participates in overload resolution only if `t_ERROR_TYPE` is
    /// constructible from `t_OTHER_ERROR_TYPE`.  This constructor is explicit
    /// if the conversion from `t_OTHER_ERROR_TYPE` to `t_ERROR_TYPE` is
    /// explicit.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
         BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                               t_OTHER_ERROR_TYPE),
         BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(
             t_ERROR_TYPE,
             t_OTHER_ERROR_TYPE));                                  // IMPLICIT

    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
         BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                               t_OTHER_ERROR_TYPE),
         BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                          t_OTHER_ERROR_TYPE));

    /// Create an `expected` object in the error state using the specified
    /// `allocator`, direct-initializing the contained error from
    /// `std::move(error.error())`.  This constructor participates in overload
    /// resolution only if `t_ERROR_TYPE` is constructible from
    /// `t_OTHER_ERROR_TYPE` and either `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is
    /// allocator-aware.  This constructor is explicit if the conversion from
    /// `t_OTHER_ERROR_TYPE` to `t_ERROR_TYPE` is explicit.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected(
         bsl::allocator_arg_t,
         AllocType allocator,
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
         BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                               t_OTHER_ERROR_TYPE),
         BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT(
             t_ERROR_TYPE,
             t_OTHER_ERROR_TYPE));                                  // IMPLICIT

    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
         bsl::allocator_arg_t,
         AllocType allocator,
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
         BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                               t_OTHER_ERROR_TYPE),
         BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                          t_OTHER_ERROR_TYPE));

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
    /// Create an `expected` object in the value state, direct-initializing the
    /// contained value from the specified `args`.  This constructor
    /// participates in overload resolution only if `t_EXPECTED_TYPE` is
    /// constructible from `t_ARGS...`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                            bsl::in_place_t,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<t_EXPECTED_TYPE,
                                               t_ARGS...>::value)
#endif
        ;

    /// Create an `expected` object in the value state using the specified
    /// `allocator`, direct-initializing the contained value from the specified
    /// `args`.  This constructor participates in overload resolution only if
    /// `t_EXPECTED_TYPE` is constructible from `t_ARGS...`, and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<t_EXPECTED_TYPE,
                                               t_ARGS...>::value)
#endif
        ;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `expected` object in the value state, direct-initializing the
    /// contained value from the specified `il` and `args`.  This constructor
    /// participates in overload resolution only if `t_EXPECTED_TYPE` is
    /// constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                            bsl::in_place_t,
                            std::initializer_list<t_INIT_LIST_TYPE>      il,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<
                     t_EXPECTED_TYPE,
                     std::initializer_list<t_INIT_LIST_TYPE>&,
                     t_ARGS...>::value)
#endif
        ;

    /// Create an `expected` object in the value state using the specified
    /// `allocator`, direct-initializing the contained value from the specified
    /// `il` and `args`.  This constructor participates in overload resolution
    /// only if `t_EXPECTED_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`, and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<
                     t_EXPECTED_TYPE,
                     std::initializer_list<t_INIT_LIST_TYPE>&,
                     t_ARGS...>::value)
#endif
        ;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

    /// Create an `expected` object in the error state, direct-initializing the
    /// contained error from the specified `args`.  This constructor
    /// participates in overload resolution only if `t_ERROR_TYPE` is
    /// constructible from `t_ARGS...`.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                            unexpect_t,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<t_ERROR_TYPE,
                                               t_ARGS...>::value)
#endif
        ;

    /// Create an `expected` object in the error state using the specified
    /// `allocator`, direct-initializing the contained error from the specified
    /// `args`.  This constructor participates in overload resolution only if
    /// `t_ERROR_TYPE` is constructible from `t_ARGS...`, and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    template <class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<t_ERROR_TYPE,
                                               t_ARGS...>::value)
#endif
        ;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
    /// Create an `expected` object in the error state, direct-initializing the
    /// contained error from the specified `il` and `args`.  This constructor
    /// participates in overload resolution only if `t_ERROR_TYPE` is
    /// constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                            unexpect_t,
                            std::initializer_list<t_INIT_LIST_TYPE>      il,
                            BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<
                     t_ERROR_TYPE,
                     std::initializer_list<t_INIT_LIST_TYPE>&,
                     t_ARGS...>::value)
#endif
        ;

    /// Create an `expected` object in the error state using the specified
    /// `allocator`, direct-initializing the contained error from the specified
    /// `il` and `args`.  This constructor participates in overload resolution
    /// only if `t_ERROR_TYPE` is constructible from
    /// `std::initializer_list<t_INIT_LIST_TYPE>&, t_ARGS...`, and either
    /// `t_EXPECTED_TYPE` or `t_ERROR_TYPE` is allocator-aware.
    template <class t_INIT_LIST_TYPE, class... t_ARGS>
    BSLS_KEYWORD_CONSTEXPR_CPP14 explicit expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_InPlaceConstructible<
                     t_ERROR_TYPE,
                     std::initializer_list<t_INIT_LIST_TYPE>&,
                     t_ARGS...>::value)
#endif
        ;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

#if defined(BSLSTL_EXPECTED_HAS_UNION_STORAGE) &&                            \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY)
    /// Create an `expected` object holding the alternative selected by
    /// `t_INDEX` -- 0 for the value, 1 for the error -- initialized directly
    /// from the result of invoking the specified `function` on the specified
    /// `args`.  This constructor exists for `transform` and `transform_error`,
    /// and can be used only when neither `t_EXPECTED_TYPE` nor `t_ERROR_TYPE`
    /// is allocator-aware and `t_EXPECTED_TYPE` is not `void`.
    template <int t_INDEX, class t_FUNCTION, class... t_ARGS>
    constexpr expected(Expected_InvokeTag<t_INDEX> tag,
                       t_FUNCTION&&                function,
                       t_ARGS&&...                 args)
    : Base(tag,
           std::forward<t_FUNCTION>(function),
           std::forward<t_ARGS>(args)...)
    {
    }
#endif

    /// Destroy this object.  Note that unlike in `std::expected`, the
    /// destructor of `bsl::expected` is not conditionally trivial.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~expected() = default;
#else  // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS
    BSLS_KEYWORD_CONSTEXPR_CPP20 ~expected() {}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_DEFAULTED_FUNCTIONS else

    // MANIPULATORS

    // Note that where a member below is described as *deleted*, or as
    // *participating in overload resolution* only under some condition, that
    // holds in C++20 and later.  Before C++20 it is declared unconditionally
    // and the condition goes unchecked, so a trait may answer `true` where a
    // C++20 build answers `false`, and a misuse is an error from inside the
    // implementation rather than a clean overload-resolution failure.  See
    // {Pre-C++20 Differences}.

    /// Assign to this object the specified `rhs`.  This operator is defined as
    /// deleted unless, for non-void `t_EXPECTED_TYPE`, `t_EXPECTED_TYPE` and
    /// `t_ERROR_TYPE` are copy assignable and copy constructible, and at least
    /// one of them is nothrow move constructible; and for void
    /// `t_EXPECTED_TYPE`, `t_ERROR_TYPE` is copy assignable and copy
    /// constructible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    expected&                              operator=(const expected&) = delete;
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected& operator=(const expected& rhs)
        requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true)) &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  bsl::is_copy_constructible<t_EXPECTED_TYPE>::value) &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected& operator=(const expected& rhs);
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Move-assign to this object the specified `rhs`.  This operator
    /// participates in overload resolution only if, for non-void
    /// `t_EXPECTED_TYPE`, `t_EXPECTED_TYPE` and `t_ERROR_TYPE` are move
    /// constructible and move assignable, and at least one of them is nothrow
    /// move constructible; and for void `t_EXPECTED_TYPE`, `t_ERROR_TYPE` is
    /// move constructible and move assignable.  Otherwise an rvalue is
    /// copy-assigned, if that is possible.
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected&
    operator=(expected&& rhs) BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
          k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
              k_VALUE_IS_NOTHROW_MOVE_ASSIGNABLE&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value&&
                      BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE,
                                                                 true))
        requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
                 BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                        true)) &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true)) &&
                 (bsl::is_void<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                  bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value));
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BSLS_KEYWORD_CONSTEXPR_CPP14 expected&
    operator=(BloombergLP::bslmf::MovableRef<expected> rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
              k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
                  k_VALUE_IS_NOTHROW_MOVE_ASSIGNABLE&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value&&
                          BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(
                              t_ERROR_TYPE,
                              true));
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else

    /// Exchange the states and contents of this object and the specified
    /// `other`.  The behavior is undefined unless this object and `other` have
    /// the same allocator.  If exchanging an object holding a value with one
    /// holding an error throws, each object keeps its state, and the
    /// alternative that was not being moved keeps its value; the alternative
    /// whose move threw is left as that move left it.  This function
    /// participates in overload resolution only if both types are swappable
    /// and move constructible and, unless `t_EXPECTED_TYPE` is `void`, at
    /// least one of them is nothrow move constructible.  Note that in C++11
    /// through C++17 the constraint is checked by a static assertion instead,
    /// so a call that violates it fails to compile rather than dropping out of
    /// overload resolution; below C++11 it is not checked.  See
    /// {Pre-C++20 Differences}.
    BSLS_KEYWORD_CONSTEXPR_CPP14 void swap(expected& other)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
              (bsl::is_void<t_EXPECTED_TYPE>::value ||
               (BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(t_EXPECTED_TYPE, true) &&
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value)) &&
              BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(t_ERROR_TYPE, true) &&
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_SwapConstraint<t_EXPECTED_TYPE, t_ERROR_TYPE>::value)
#endif
        ;

    template <class t_ARG BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(
                                                            t_EXPECTED_TYPE)>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_void<t_EXPECTED_TYPE>::value &&
            !bsl::is_same<expected,
                          typename bsl::remove_cvref<t_ARG>::type>::value &&
            !bsl::Unexpected_IsBslUnexpected<
                typename bsl::remove_cvref<t_ARG>::type>::value &&
            BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
            Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
            (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        expected&>::type
    operator=(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          const t_OTHER_ERROR_TYPE&,
                                          true) &&
            (bsl::is_void<t_EXPECTED_TYPE>::value ||
             bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 const t_OTHER_ERROR_TYPE&>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        expected&>::type
    operator=(const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs);

    /// Assign to this object the error state from the specified `rhs`
    /// unexpected object.
    template <class t_OTHER_ERROR_TYPE>
    BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                         t_OTHER_ERROR_TYPE,
                                         true) &&
            BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                          t_OTHER_ERROR_TYPE,
                                          true) &&
            (bsl::is_void<t_EXPECTED_TYPE>::value ||
             bsl::Expected_IsNothrowBuild<
                 t_ERROR_TYPE,
                 t_OTHER_ERROR_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
             bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
        expected&>::type
    operator=(
           BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>)
               rhs);

    // ACCESSORS

    /// Return `true` if this object contains a valid value, and `false`
    /// otherwise.
    BSLA_NODISCARD BSLS_KEYWORD_CONSTEXPR_CPP14 BSLS_KEYWORD_EXPLICIT
    operator bool() const BSLS_KEYWORD_NOEXCEPT;

    // Note that the monadic operations take no allocator; see
    // {Allocators and the Monadic Operations}.  Whether to add overloads that
    // take one is {DRQS 180633790}.

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
    /// If this object contains a value, invoke the specified `func` with the
    /// contained value as an argument and return the result of that
    /// invocation; otherwise, return an `expected` object in the unexpected
    /// state with the same error value as this object.  Note that `func` must
    /// return a specialization of `bsl::expected` with the same error type as
    /// this object.  Each overload participates in overload resolution only
    /// if `t_ERROR_TYPE` is constructible from `error()` with the overload's
    /// value category.
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  t_ERROR_TYPE&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto and_then(t_FUNCTION&& func) &;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  t_ERROR_TYPE&&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto and_then(t_FUNCTION&& func) &&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  const t_ERROR_TYPE&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto and_then(t_FUNCTION&& func) const&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  const t_ERROR_TYPE&&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto and_then(t_FUNCTION&& func) const&&;

    /// If this object does not contain a value, invoke the specified `func`
    /// with the contained error as an argument and return the result of that
    /// invocation; otherwise, return an `expected` object with the same value
    /// as this object.  Note that `func` must return a specialization of
    /// `bsl::expected` with the same value type as this object.  Each overload
    /// participates in overload resolution only if `t_EXPECTED_TYPE` is `void`
    /// or constructible from `**this` with the overload's value category.
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::Lvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto or_else(t_FUNCTION&& func) &;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::Rvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto or_else(t_FUNCTION&& func) &&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstLvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto or_else(t_FUNCTION&& func) const&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstRvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto or_else(t_FUNCTION&& func) const&&;

    /// If this object contains a value, invoke the specified `func` with the
    /// contained value (or no argument for `void` value type) and return an
    /// `expected` object containing the result; otherwise, return an
    /// `expected` object in the unexpected state with the same error value as
    /// this object.  If neither the result's value type nor its error type
    /// is allocator-aware, the result is initialized directly from the
    /// invocation of `func`, as in the standard: nothing is moved, and the
    /// result's value type need not be movable.  Otherwise the value is moved
    /// into place once, and must be movable.  See
    /// {Allocators and the Monadic Operations}.  Each overload participates
    /// in overload resolution only if `t_ERROR_TYPE` is constructible from
    /// `error()` with the overload's value category.
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  t_ERROR_TYPE&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform(t_FUNCTION&& func) &;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  t_ERROR_TYPE&&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform(t_FUNCTION&& func) &&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  const t_ERROR_TYPE&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform(t_FUNCTION&& func) const&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  const t_ERROR_TYPE&&,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform(t_FUNCTION&& func) const&&;

    /// If this object does not contain a value, invoke the specified `func`
    /// with the contained error as an argument and return an `expected` object
    /// in the unexpected state containing the result; otherwise, return an
    /// `expected` object with the same value as this object.  If neither the
    /// value type nor the result's error type is allocator-aware, the error is
    /// initialized directly from the invocation of `func`, as in the standard:
    /// nothing is moved, and the result's error type need not be movable.
    /// Otherwise it is moved into place once, and must be movable.  See
    /// {Allocators and the Monadic Operations}.  Each overload participates in
    /// overload resolution only if `t_EXPECTED_TYPE` is `void` or
    /// constructible from `**this` with the overload's value category.
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::Lvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform_error(t_FUNCTION&& func) &;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::Rvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform_error(t_FUNCTION&& func) &&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstLvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform_error(
                                                     t_FUNCTION&& func) const&;
    template <class t_FUNCTION,
              typename Expected_Propagates<
                  typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstRvalue,
                  t_FUNCTION>::type = 0>
    BSLS_KEYWORD_CONSTEXPR_CPP14 auto transform_error(
                                                    t_FUNCTION&& func) const&&;
#else  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

    // Before C++17 these four families cannot deduce their return type, so
    // each returns this very `expected` instantiation and requires its
    // callable to return that -- or `t_EXPECTED_TYPE` for `transform`, or
    // `t_ERROR_TYPE` for `transform_error` -- possibly cv- or
    // reference-qualified.  See the note on `Expected_AndThenImp` above.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#define BSLSTL_EXPECTED_MONADIC_DECL(NAME)                                    \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)&;       \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)&&;      \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const&; \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const&&
#else
#define BSLSTL_EXPECTED_MONADIC_DECL(NAME)                                    \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func);        \
    template <class t_FUNCTION>                                               \
    expected NAME(BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const
#endif

    /// If this object contains a value, invoke the specified `func` with the
    /// contained value as an argument and return the result of that
    /// invocation; otherwise, return an `expected` object in the unexpected
    /// state with the same error value as this object.  `func` must return
    /// this `expected` instantiation.
    BSLSTL_EXPECTED_MONADIC_DECL(and_then);

    /// If this object does not contain a value, invoke the specified `func`
    /// with the contained error as an argument and return the result of that
    /// invocation; otherwise, return a copy of this object.  `func` must
    /// return this `expected` instantiation.
    BSLSTL_EXPECTED_MONADIC_DECL(or_else);

    /// If this object contains a value, invoke the specified `func` with the
    /// contained value (or no argument for a `void` value type) and return an
    /// `expected` holding the result; otherwise, return an `expected` in the
    /// unexpected state with the same error.  `func` must return
    /// `t_EXPECTED_TYPE`.
    BSLSTL_EXPECTED_MONADIC_DECL(transform);

    /// If this object does not contain a value, invoke the specified `func`
    /// with the contained error and return an `expected` in the unexpected
    /// state holding the result; otherwise, return a copy of this object.
    /// `func` must return `t_ERROR_TYPE`.
    BSLSTL_EXPECTED_MONADIC_DECL(transform_error);

#undef BSLSTL_EXPECTED_MONADIC_DECL
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY else

    // ACCESSORS AND MANIPULATORS INHERITED FROM `Expected_Base`
    //
    // Most of this type's interface comes from its component-private base
    // class, which is where the four storage strategies differ.  The
    // declarations are repeated here, commented out, so that the whole
    // contract of `bsl::expected` can be read in one place.  Each is
    // documented at its real declaration.
    //
    //   bool            has_value() const;
    //   explicit        operator bool() const;    // declared above
    //
    //   t_EXPECTED_TYPE&        value();          // 4 ref-qualified overloads
    //   t_EXPECTED_TYPE&        operator*();      // 4 ref-qualified overloads
    //   t_EXPECTED_TYPE        *operator->();     // and a `const` overload
    //   t_ERROR_TYPE&           error();          // 4 ref-qualified overloads
    //
    //   template <class t_TYPE>
    //   t_EXPECTED_TYPE value_or(t_TYPE&& value) const;  // less `volatile`
    //   template <class t_TYPE>
    //   t_ERROR_TYPE    error_or(t_TYPE&& error) const;
    //
    //   template <class... t_ARGS>
    //   t_EXPECTED_TYPE& emplace(t_ARGS&&... args);
    //
    //   allocator_type get_allocator() const;     // only when AA
    //
    // `allocator_type` itself is inherited too, from
    // `Expected_AllocatorMember`, and so exists only when this type is
    // allocator-aware.

    // HIDDEN FRIENDS

    /// Exchange the states and contents of the specified `x` and `y` objects.
    /// The behavior is undefined unless `x` and `y` have the same allocator.
    /// This function is constrained as the member `swap` is, and in C++20
    /// participates in overload resolution only under that constraint.  Note
    /// that on MSVC it is a function template whose parameter is never
    /// deduced, constrained with `enable_if`: a `requires` clause on a
    /// non-template friend crashes MSVC 2022 (C1001).
#ifdef BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE
    template <class t_DEFERRED = void,
              typename bsl::enable_if<
                  Expected_DeferredSwapConstraint<t_EXPECTED_TYPE,
                                                  t_ERROR_TYPE,
                                                  t_DEFERRED>::value,
                  int>::type = 0>
    friend constexpr void swap(expected& x, expected& y)
        noexcept(noexcept(x.swap(y)))
#else
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 void swap(expected& x, expected& y)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                                     BSLS_KEYWORD_NOEXCEPT_OPERATOR(x.swap(y)))
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
        requires(Expected_SwapConstraint<t_EXPECTED_TYPE, t_ERROR_TYPE>::value)
#endif
#endif
    {
        x.swap(y);
    }

    /// Return `true` if the specified `x` and `y` have the same `has_value()`
    /// state and, if that state is `true`, their contained values are equal or
    /// `t_EXPECTED_TYPE` is `void`, or, if that state is `false`, their
    /// contained errors are equal; return `false` otherwise.  This operator
    /// participates in overload resolution only if `t_EXPECTED_TYPE` and
    /// `t_EXP` are either both `void` or both non-`void` and comparable, and
    /// `t_ERROR_TYPE` and `t_ERR` are comparable.
    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE),
        class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::is_void<t_EXPECTED_TYPE>::value == bsl::is_void<t_EXP>::value &&
            (bsl::is_void<t_EXPECTED_TYPE>::value ||
             bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                  t_EXP>::value) &&
            bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator==(const expected& x, const expected<t_EXP, t_ERR>& y)
    {
        if (x.has_value() != y.has_value()) {
            return false;                                             // RETURN
        }

        if (!x.has_value()) {
            return static_cast<bool>(x.error() == y.error());         // RETURN
        }

        return Expected_ValuesEqual(x, y, bsl::is_void<t_EXPECTED_TYPE>());
    }

    /// Return `true` if the corresponding `operator==` on the specified `x`
    /// and `y` would return `false`, and `false` otherwise.
    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE),
        class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::is_void<t_EXPECTED_TYPE>::value == bsl::is_void<t_EXP>::value &&
            (bsl::is_void<t_EXPECTED_TYPE>::value ||
             bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                  t_EXP>::value) &&
            bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator!=(const expected& x, const expected<t_EXP, t_ERR>& y)
    {
        return !(x == y);
    }

    /// Return `true` if the specified `exp` contains a value and that value
    /// and the specified `val` compare equal, and `false` otherwise.  This
    /// operator participates in overload resolution only if `t_EXPECTED_TYPE`
    /// is not `void`, `t_EXP` is a specialization of neither `bsl::expected`
    /// nor `bsl::unexpected`, and the two values are comparable.
    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_void<t_EXPECTED_TYPE>::value &&
            !bsl::Expected_IsBslExpected<t_EXP>::value &&
            !bsl::Unexpected_IsBslUnexpected<t_EXP>::value &&
            bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                 t_EXP>::value,
        bool>::type
    operator==(const expected& exp, const t_EXP& val)
    {
        return exp.has_value() && static_cast<bool>(*exp == val);
    }

    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_void<t_EXPECTED_TYPE>::value &&
            !bsl::Expected_IsBslExpected<t_EXP>::value &&
            !bsl::Unexpected_IsBslUnexpected<t_EXP>::value &&
            bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                 t_EXP>::value,
        bool>::type
    operator==(const t_EXP& val, const expected& exp)
    {
        return exp.has_value() && static_cast<bool>(*exp == val);
    }

    /// Return `true` if the corresponding `operator==` on the specified `exp`
    /// and `val` would return `false`, and `false` otherwise.
    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_void<t_EXPECTED_TYPE>::value &&
            !bsl::Expected_IsBslExpected<t_EXP>::value &&
            !bsl::Unexpected_IsBslUnexpected<t_EXP>::value &&
            bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                 t_EXP>::value,
        bool>::type
    operator!=(const expected& exp, const t_EXP& val)
    {
        return !(exp == val);
    }

    template <
        class t_EXP BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_EXPECTED_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        !bsl::is_void<t_EXPECTED_TYPE>::value &&
            !bsl::Expected_IsBslExpected<t_EXP>::value &&
            !bsl::Unexpected_IsBslUnexpected<t_EXP>::value &&
            bsl::Unexpected_IsEqualityComparable<t_EXPECTED_TYPE,
                                                 t_EXP>::value,
        bool>::type
    operator!=(const t_EXP& val, const expected& exp)
    {
        return !(exp == val);
    }

    /// Return `true` if the specified `exp` does not contain a value and its
    /// contained error and the error contained in the specified `err` compare
    /// equal, and `false` otherwise.  This operator participates in overload
    /// resolution only if the two errors are comparable.  Note that, unlike
    /// the value comparison above, these overloads are available for the
    /// `t_EXPECTED_TYPE == void` specialization.
    template <class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator==(const expected& exp, const unexpected<t_ERR>& err)
    {
        return !exp.has_value() &&
               static_cast<bool>(exp.error() == err.error());
    }

    template <class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator==(const unexpected<t_ERR>& err, const expected& exp)
    {
        return !exp.has_value() &&
               static_cast<bool>(exp.error() == err.error());
    }

    /// Return `true` if the corresponding `operator==` on the specified `exp`
    /// and `err` would return `false`, and `false` otherwise.
    template <class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator!=(const expected& exp, const unexpected<t_ERR>& err)
    {
        return !(exp == err);
    }

    template <class t_ERR BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG(t_ERROR_TYPE)>
    friend BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
        bsl::Unexpected_IsEqualityComparable<t_ERROR_TYPE, t_ERR>::value,
        bool>::type
    operator!=(const unexpected<t_ERR>& err, const expected& exp)
    {
        return !(exp == err);
    }
};

/// This component-private metafunction provides, as `type`, the error type
/// of the `bsl::expected` that `make_unexpected_error` returns for an argument
/// of the (template parameter) `t_ERROR_TYPE`: its decayed type.  In C++03,
/// where the parameter is a `const t_ERROR_TYPE&`, any `bslmf::MovableRef` is
/// removed first, and an array decays to a pointer to `const`, as the
/// argument is.
template <class t_ERROR_TYPE>
struct Expected_DecayedError
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
: bsl::decay<t_ERROR_TYPE> {
#else
: bsl::decay<const typename BloombergLP::bslmf::MovableRefUtil::
                 RemoveReference<t_ERROR_TYPE>::type> {
#endif
};

/// Create and return an `expected<t_EXPECTED_TYPE, E>` object in the error
/// state, direct-initializing the contained error from the specified
/// `error`, where `E` is the decayed type of `error`.  `t_EXPECTED_TYPE`
/// cannot be deduced and must be supplied explicitly, e.g.
/// `bsl::make_unexpected_error<int>(someError)`.  If the resulting `expected`
/// is allocator-aware, the currently installed default allocator is used to
/// supply memory.  This is a free-function alternative to
/// `expected<t_EXPECTED_TYPE, E>(bsl::unexpect, error)`, useful when the
/// full `expected` type is otherwise unnamed, such as in a `return`
/// statement.  Note that passing a string literal deduces `E` as
/// `const char *`, not `bsl::string`; supply both template arguments
/// explicitly (as in `bsl::make_unexpected_error<int, bsl::string>(...)`) to
/// get a specific error type from an argument that does not already have that
/// type.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
BSLS_KEYWORD_CONSTEXPR_CPP14
expected<t_EXPECTED_TYPE, typename Expected_DecayedError<t_ERROR_TYPE>::type>
make_unexpected_error(BSLS_COMPILERFEATURES_FORWARD_REF(t_ERROR_TYPE) error);

/// Create and return an `expected<t_EXPECTED_TYPE, E>` object in the error
/// state using the specified `allocator`, direct-initializing the contained
/// error from the specified `error`, where `E` is the decayed type of
/// `error`.  `t_EXPECTED_TYPE` cannot be deduced and must be supplied
/// explicitly.  Unlike converting a `bsl::unexpected` into an `expected`,
/// which always uses the currently installed default allocator, this
/// constructs the `expected` object directly, so `allocator` is the one
/// that ends up installed.  This is a free-function alternative to
/// `expected<t_EXPECTED_TYPE, E>(bsl::allocator_arg, allocator,
/// bsl::unexpect, error)`.  Note that passing a string literal deduces `E`
/// as `const char *`, not `bsl::string`; supply both template arguments
/// explicitly to get a specific error type from an argument that does not
/// already have that type.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
BSLS_KEYWORD_CONSTEXPR_CPP14
expected<t_EXPECTED_TYPE, typename Expected_DecayedError<t_ERROR_TYPE>::type>
make_unexpected_error(
     bsl::allocator_arg_t,
     typename expected<t_EXPECTED_TYPE,
                       typename Expected_DecayedError<t_ERROR_TYPE>::type>::
         AllocType                                   allocator,
     BSLS_COMPILERFEATURES_FORWARD_REF(t_ERROR_TYPE) error);

/// Create and return an `expected<t_EXPECTED_TYPE, t_ERROR_TYPE>` object in
/// the error state, direct-initializing the contained error from the
/// specified `arg`.  Both template arguments are supplied explicitly, e.g.
/// `bsl::make_unexpected_error<int, bsl::string>("message")`.  No temporary
/// `t_ERROR_TYPE` is made from `arg`.  If the resulting `expected` is
/// allocator-aware, the currently installed default allocator is used to
/// supply memory.  This overload participates in overload resolution unless
/// `arg` is a non-`const` rvalue of type `t_ERROR_TYPE`; the overload above
/// serves that case.  Note that the overload above cannot bind an lvalue or
/// a `const` rvalue once both template arguments are supplied.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, class t_ARG>
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::enable_if<
    !bsl::is_same<t_ARG, t_ERROR_TYPE>::value,
    expected<t_EXPECTED_TYPE, t_ERROR_TYPE> >::type
make_unexpected_error(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) arg);

/// Create and return an `expected<t_EXPECTED_TYPE, t_ERROR_TYPE>` object in
/// the error state using the specified `allocator`, direct-initializing the
/// contained error from the specified `arg`.  Both template arguments are
/// supplied explicitly.  No temporary `t_ERROR_TYPE` is made from `arg`, so
/// the error takes memory only from `allocator`.  This overload
/// participates in overload resolution unless `arg` is a non-`const` rvalue
/// of type `t_ERROR_TYPE`; the overload above serves that case.
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, class t_ARG>
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::enable_if<
    !bsl::is_same<t_ARG, t_ERROR_TYPE>::value,
    expected<t_EXPECTED_TYPE, t_ERROR_TYPE> >::type
make_unexpected_error(
       bsl::allocator_arg_t,
       typename expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::AllocType allocator,
       BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG)                    arg);

}  // close namespace bsl

// ============================================================================
//                           INLINE DEFINITIONS
// ============================================================================

                            // -------------------
                            // class Expected_Base
                            // -------------------

// PRIVATE MANIPULATORS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::Expected_Base<t_EXPECTED_TYPE,
                            t_ERROR_TYPE,
                            t_USES_BSLMA>::ValueVariant&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::content()
{
    return d_variant;
}

// PRIVATE ACCESSORS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
const typename bsl::Expected_Base<t_EXPECTED_TYPE,
                                  t_ERROR_TYPE,
                                  t_USES_BSLMA>::ValueVariant&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::content()
                                                                         const
{
    return d_variant;
}

// PRIVATE CLASS METHODS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
typename bsl::Expected_Base<t_EXPECTED_TYPE,
                            t_ERROR_TYPE,
                            t_USES_BSLMA>::VariantStorage
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    convertVariant(
                const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
{
    if (other.has_value()) {
        return VariantStorage(bsl::in_place_index_t<0>(), *other);    // RETURN
    }
    return VariantStorage(bsl::in_place_index_t<1>(), other.error());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
typename bsl::Expected_Base<t_EXPECTED_TYPE,
                            t_ERROR_TYPE,
                            t_USES_BSLMA>::VariantStorage
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    convertVariant(
            AllocType                                               allocator,
            const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
{
    if (other.has_value()) {
        return VariantStorage(bsl::allocator_arg,                     // RETURN
                              allocator,
                              bsl::in_place_index_t<0>(),
                              *other);
    }
    return VariantStorage(bsl::allocator_arg,
                          allocator,
                          bsl::in_place_index_t<1>(),
                          other.error());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
typename bsl::Expected_Base<t_EXPECTED_TYPE,
                            t_ERROR_TYPE,
                            t_USES_BSLMA>::VariantStorage
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    convertVariant(
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other)
{
    expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& source =
                                                 BSLSTL_EXPECTED_ACCESS(other);
    if (source.has_value()) {
        return VariantStorage(                                        // RETURN
                          bsl::in_place_index_t<0>(),
                          BloombergLP::bslmf::MovableRefUtil::move(*source));
    }
    return VariantStorage(
                     bsl::in_place_index_t<1>(),
                     BloombergLP::bslmf::MovableRefUtil::move(source.error()));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
typename bsl::Expected_Base<t_EXPECTED_TYPE,
                            t_ERROR_TYPE,
                            t_USES_BSLMA>::VariantStorage
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    convertVariant(
                  AllocType allocator,
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other)
{
    expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& source =
                                                 BSLSTL_EXPECTED_ACCESS(other);
    if (source.has_value()) {
        return VariantStorage(                                        // RETURN
                          bsl::allocator_arg,
                          allocator,
                          bsl::in_place_index_t<0>(),
                          BloombergLP::bslmf::MovableRefUtil::move(*source));
    }
    return VariantStorage(bsl::allocator_arg,
                          allocator,
                          bsl::in_place_index_t<1>(),
                          BloombergLP::bslmf::MovableRefUtil::move(
                                                              source.error()));
}

// CREATORS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    Expected_Base()
: d_variant(bsl::in_place_index_t<0>())
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator)
: d_variant(bsl::allocator_arg, allocator, bsl::in_place_index_t<0>())
{
}

#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                                      Expected_Base&& original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                        BloombergLP::bslmf::MovableRef<Expected_Base> original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
: d_variant(BloombergLP::bslmf::MovableRefUtil::move(
                                   BSLSTL_EXPECTED_ACCESS(original).d_variant))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                                 const Expected_Base& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)))
#endif
: d_variant(BSLSTL_EXPECTED_ACCESS(original).d_variant)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                                const Expected_Base& original)
: d_variant(bsl::allocator_arg,
            allocator,
            BSLSTL_EXPECTED_ACCESS(original).d_variant)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                                     bsl::allocator_arg_t,
                                                     AllocType       allocator,
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                                     Expected_Base&& original)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BloombergLP::bslmf::MovableRef<Expected_Base> original)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
: d_variant(bsl::allocator_arg,
            allocator,
            BloombergLP::bslmf::MovableRefUtil::move(
                                   BSLSTL_EXPECTED_ACCESS(original).d_variant))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                 const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
: d_variant(convertVariant(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
: d_variant(convertVariant(allocator, other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other)
: d_variant(convertVariant(BloombergLP::bslmf::MovableRefUtil::move(other)))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                  bsl::allocator_arg_t,
                  AllocType allocator,
                  BSLMF_MOVABLEREF_DEDUCE(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other)
: d_variant(convertVariant(allocator,
                           BloombergLP::bslmf::MovableRefUtil::move(other)))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_VALUE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                              BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value)
: d_variant(bsl::in_place_index_t<0>(),
            BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_VALUE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                          bsl::allocator_arg_t,
                          AllocType                                  allocator,
                          BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<0>(),
            BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                                   const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_variant(bsl::in_place_index_t<1>(), BSLSTL_EXPECTED_ACCESS(error).error())
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                               bsl::allocator_arg_t,
                               AllocType                             allocator,
                               const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<1>(),
            BSLSTL_EXPECTED_ACCESS(error).error())
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_variant(bsl::in_place_index_t<1>(),
            BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
     bsl::allocator_arg_t,
     AllocType                                               allocator,
     BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<1>(),
            BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::in_place_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::in_place_index_t<0>(),
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             bsl::in_place_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<0>(),
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::in_place_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::in_place_index_t<0>(),
            il,
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             bsl::in_place_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<0>(),
            il,
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             unexpect_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::in_place_index_t<1>(),
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             unexpect_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<1>(),
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             unexpect_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::in_place_index_t<1>(),
            il,
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::Expected_Base(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             unexpect_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_variant(bsl::allocator_arg,
            allocator,
            bsl::in_place_index_t<1>(),
            il,
            BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// PRIVATE MANIPULATORS
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitValueImp(bsl::integral_constant<int, 0>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    d_variant.template emplace<0>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceOverError(bsl::true_type,
                     BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    reinitValue(BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceOverError(bsl::false_type,
                     BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    d_variant.template emplace<0>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceValue(bsl::false_type,
                 BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    d_variant.template emplace<0>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceValue(bsl::true_type,
                 BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    if (!has_value()) {
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
        typedef bsl::true_type UseReinit;
#else
        // Below C++11, `reinitValue` is safe when either move is known not to
        // throw.  Otherwise it would stash the error, and a stash needs the
        // error's move, which may be a copy the error type does not offer.
        // `emplace` does not require one, so in that case build the value in
        // place, as documented in {Pre-C++20 Differences}.
        typedef bsl::integral_constant<
            bool,
            bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
                bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value>
                                                                    UseReinit;
#endif
        emplaceOverError(UseReinit(),
                         BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
        return;                                                       // RETURN
    }

    // Build the new value first; if that throws, `*this` is untouched.  The
    // temporary uses this object's allocator, so moving out of it really is
    // a (non-allocating) move.
    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(tmp.address(),
                   bsl::true_type(),
                   bsl::in_place_index_t<0>(),
                   BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    replaceValue(bsl::get<0>(tmp.object()),
                 bsl::integral_constant<
                     bool,
                     bsl::is_nothrow_move_constructible<
                                                  t_EXPECTED_TYPE>::value>());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INDEX, class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceVariant(ValueVariant                                *address,
                   bsl::true_type,
                   t_INDEX                                      index,
                   BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args) const
{
    ::new (static_cast<void *>(address))
        ValueVariant(bsl::allocator_arg,
                     d_variant.get_allocator(),
                     index,
                     BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INDEX, class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    emplaceVariant(ValueVariant                                *address,
                   bsl::false_type,
                   t_INDEX                                      index,
                   BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args) const
{
    ::new (static_cast<void *>(address))
        ValueVariant(index, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitValueImp(bsl::integral_constant<int, 1>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    // Build the replacement first; if that throws, `*this` is untouched.  The
    // temporary uses this object's allocator, so moving out of it really is a
    // (non-allocating, non-throwing) move.
    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(tmp.address(),
                   bsl::integral_constant<bool, t_USES_BSLMA>(),
                   bsl::in_place_index_t<0>(),
                   BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    d_variant.template emplace<0>(
          BloombergLP::bslmf::MovableRefUtil::move(bsl::get<0>(tmp.object())));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitValueImp(bsl::integral_constant<int, 2>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    // `t_EXPECTED_TYPE`'s move may throw, so -- as guaranteed by the
    // constraints on every caller -- `t_ERROR_TYPE`'s must not: stash the
    // error and put it back if constructing the value throws.
    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(
            tmp.address(),
            bsl::integral_constant<bool, t_USES_BSLMA>(),
            bsl::in_place_index_t<1>(),
            BloombergLP::bslmf::MovableRefUtil::move(bsl::get<1>(content())));
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    BSLS_TRY {
        d_variant.template emplace<0>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                    args)...);
    }
    BSLS_CATCH(...) {
        d_variant.template emplace<1>(
          BloombergLP::bslmf::MovableRefUtil::move(bsl::get<1>(tmp.object())));
        BSLS_RETHROW;                                                  // THROW
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::reinitValue(
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    BSLS_ASSERT(!has_value());

    reinitValueImp(
                  Expected_VariantReinitStrategy<t_EXPECTED_TYPE, t_ARGS...>(),
                   BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitErrorImp(bsl::integral_constant<int, 0>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    d_variant.template emplace<1>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitErrorImp(bsl::integral_constant<int, 1>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(tmp.address(),
                   bsl::integral_constant<bool, t_USES_BSLMA>(),
                   bsl::in_place_index_t<1>(),
                   BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    d_variant.template emplace<1>(
          BloombergLP::bslmf::MovableRefUtil::move(bsl::get<1>(tmp.object())));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    reinitErrorImp(bsl::integral_constant<int, 2>,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(
            tmp.address(),
            bsl::integral_constant<bool, t_USES_BSLMA>(),
            bsl::in_place_index_t<0>(),
            BloombergLP::bslmf::MovableRefUtil::move(bsl::get<0>(content())));
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    BSLS_TRY {
        d_variant.template emplace<1>(BSLS_COMPILERFEATURES_FORWARD(t_ARGS,
                                                                    args)...);
    }
    BSLS_CATCH(...) {
        d_variant.template emplace<0>(
          BloombergLP::bslmf::MovableRefUtil::move(bsl::get<0>(tmp.object())));
        BSLS_RETHROW;                                                  // THROW
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::reinitError(
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
{
    BSLS_ASSERT(has_value());

    reinitErrorImp(Expected_VariantReinitStrategy<t_ERROR_TYPE, t_ARGS...>(),
                   BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
}
#endif

// MANIPULATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator=(
                                                      const Expected_Base& rhs)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
             bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (BSLSTL_EXPECTED_ACCESS(rhs).has_value()) {
        if (has_value()) {
            bsl::get<0>(content()) =
                            bsl::get<0>(BSLSTL_EXPECTED_ACCESS(rhs).content());
        }
        else {
            reinitValue(bsl::get<0>(BSLSTL_EXPECTED_ACCESS(rhs).content()));
        }
    }
    else {
        if (has_value()) {
            reinitError(bsl::get<1>(BSLSTL_EXPECTED_ACCESS(rhs).content()));
        }
        else {
            bsl::get<1>(content()) =
                            bsl::get<1>(BSLSTL_EXPECTED_ACCESS(rhs).content());
        }
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator=(
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                                           Expected_Base&& rhs)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BloombergLP::bslmf::MovableRef<Expected_Base> rhs)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                    BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                               true) &&
                bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
                BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
             (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (BSLSTL_EXPECTED_ACCESS(rhs).has_value()) {
        if (has_value()) {
            bsl::get<0>(content()) = BloombergLP::bslmf::MovableRefUtil::move(
                           bsl::get<0>(BSLSTL_EXPECTED_ACCESS(rhs).content()));
        }
        else {
            reinitValue(BloombergLP::bslmf::MovableRefUtil::move(
                          bsl::get<0>(BSLSTL_EXPECTED_ACCESS(rhs).content())));
        }
    }
    else {
        if (has_value()) {
            reinitError(BloombergLP::bslmf::MovableRefUtil::move(
                          bsl::get<1>(BSLSTL_EXPECTED_ACCESS(rhs).content())));
        }
        else {
            bsl::get<1>(content()) = BloombergLP::bslmf::MovableRefUtil::move(
                           bsl::get<1>(BSLSTL_EXPECTED_ACCESS(rhs).content()));
        }
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_ARG>
inline
typename bsl::enable_if<
    !bsl::is_same<
        bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>,
        typename bsl::remove_cvref<t_ARG>::type>::value &&
        !bsl::Unexpected_IsBslUnexpected<
            typename bsl::remove_cvref<t_ARG>::type>::value &&
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
        bsl::Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
        (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator=(
                                  BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) rhs)
{
    if (has_value()) {
        bsl::get<0>(content()) = BSLS_COMPILERFEATURES_FORWARD(t_ARG, rhs);
    }
    else {
        reinitValue(BSLS_COMPILERFEATURES_FORWARD(t_ARG, rhs));
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                     const t_OTHER_ERROR_TYPE&,
                                     true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      const t_OTHER_ERROR_TYPE&,
                                      true) &&
        (bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             const t_OTHER_ERROR_TYPE&>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator=(
                                const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs)
{
    if (has_value()) {
        reinitError(BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    else {
        bsl::get<1>(content()) = BSLSTL_EXPECTED_ACCESS(rhs).error();
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE, t_OTHER_ERROR_TYPE, true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      t_OTHER_ERROR_TYPE,
                                      true) &&
        (bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             t_OTHER_ERROR_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator=(
      BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>) rhs)
{
    if (has_value()) {
        reinitError(BloombergLP::bslmf::MovableRefUtil::move(
                                         BSLSTL_EXPECTED_ACCESS(rhs).error()));
    }
    else {
        bsl::get<1>(content()) = BloombergLP::bslmf::MovableRefUtil::move(
                                          BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    return *this;
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
typename bsl::enable_if<
    bsl::Expected_IsNothrowConstructible<t_EXPECTED_TYPE, t_ARGS...>::value &&
        bsl::Expected_CanCommitEmplace<t_EXPECTED_TYPE, t_ERROR_TYPE>::value,
    t_EXPECTED_TYPE&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::emplace(
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
        !BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value)
{
    emplaceValue(
        bsl::integral_constant<
            bool,
            BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value>(),
        BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
    return bsl::get<0>(content());
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
typename bsl::enable_if<
    bsl::Expected_IsNothrowConstructible<
        t_EXPECTED_TYPE,
        std::initializer_list<t_INIT_LIST_TYPE>&,
        t_ARGS...>::value &&
        bsl::Expected_CanCommitEmplace<t_EXPECTED_TYPE, t_ERROR_TYPE>::value,
    t_EXPECTED_TYPE&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::emplace(
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
        !BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value)
{
    emplaceValue(
        bsl::integral_constant<
            bool,
            BloombergLP::bslma::UsesBslmaAllocator<t_EXPECTED_TYPE>::value>(),
        il,
        BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...);
    return bsl::get<0>(content());
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::swap(
                                                          Expected_Base& other)
{
    // Neither this `swap` nor the free one handles unequal allocators by
    // copying, so neither requires copyable alternatives.  See "Swapping
    // objects with unequal allocators is undefined" in the implementation
    // notes.

    Expected_Base& rhs = BSLSTL_EXPECTED_ACCESS(other);

    BSLS_ASSERT(Expected_SameAllocator(
                              *this,
                              rhs,
                              bsl::integral_constant<bool, t_USES_BSLMA>()));

    if (has_value() == rhs.has_value()) {
        d_variant.swap(rhs.d_variant);
        return;                                                       // RETURN
    }

    if (!has_value()) {
        rhs.swap(*this);
        return;                                                       // RETURN
    }

    // `*this` holds a value and `other` holds an error.  Follow
    // [expected.object.swap]: move whichever alternative has a non-throwing
    // move into a temporary first, so that a throwing move leaves both
    // operands in their original states.
    swapMixedImp(
               rhs,
               bsl::integral_constant<
                   bool,
                   bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value>());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    swapMixedImp(Expected_Base& other, bsl::true_type)
{
    typedef BloombergLP::bslmf::MovableRefUtil MoveUtil;

    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(tmp.address(),
                   bsl::integral_constant<bool, t_USES_BSLMA>(),
                   bsl::in_place_index_t<1>(),
                   MoveUtil::move(bsl::get<1>(other.content())));
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    BSLS_TRY {
        other.d_variant.template emplace<0>(
                                  MoveUtil::move(bsl::get<0>(content())));
    }
    BSLS_CATCH(...) {
        other.d_variant.template emplace<1>(
                             MoveUtil::move(bsl::get<1>(tmp.object())));
        BSLS_RETHROW;                                                  // THROW
    }
    d_variant.template emplace<1>(MoveUtil::move(bsl::get<1>(tmp.object())));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    swapMixedImp(Expected_Base& other, bsl::false_type)
{
    typedef BloombergLP::bslmf::MovableRefUtil MoveUtil;

    BloombergLP::bsls::ObjectBuffer<ValueVariant> tmp;
    emplaceVariant(tmp.address(),
                   bsl::integral_constant<bool, t_USES_BSLMA>(),
                   bsl::in_place_index_t<0>(),
                   MoveUtil::move(bsl::get<0>(content())));
    BloombergLP::bslma::DestructorGuard<ValueVariant> guard(tmp.address());

    BSLS_TRY {
        d_variant.template emplace<1>(
                            MoveUtil::move(bsl::get<1>(other.content())));
    }
    BSLS_CATCH(...) {
        d_variant.template emplace<0>(
                             MoveUtil::move(bsl::get<0>(tmp.object())));
        BSLS_RETHROW;                                                  // THROW
    }
    other.d_variant.template emplace<0>(
                             MoveUtil::move(bsl::get<0>(tmp.object())));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    replaceValue(t_EXPECTED_TYPE& value, bsl::true_type)
{
    d_variant.template emplace<0>(
                             BloombergLP::bslmf::MovableRefUtil::move(value));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
void bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    replaceValue(t_EXPECTED_TYPE& value, bsl::false_type)
{
    bsl::get<0>(content()) = BloombergLP::bslmf::MovableRefUtil::move(value);
}

// ACCESSORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
typename bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    AllocType
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
        get_allocator() const BSLS_KEYWORD_NOEXCEPT
{
    return d_variant.get_allocator();
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
bool
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    has_value() const BSLS_KEYWORD_NOEXCEPT
{
    return d_variant.index() == 0;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_ERROR_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error()
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    BSLS_ASSERT_OPT(!has_value());

    return bsl::get<1>(content());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_ERROR_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error() const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    BSLS_ASSERT_OPT(!has_value());

    return bsl::get<1>(content());
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_ERROR_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error() &&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(bsl::get<1>(content()));
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_ERROR_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error()
    const&&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(bsl::get<1>(content()));
}
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value_or(
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) value) const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    typedef typename bsl::remove_volatile<t_EXPECTED_TYPE>::type Value;

    if (has_value()) {
        return bsl::get<0>(content());
    }
    return static_cast<Value>(BSLS_COMPILERFEATURES_FORWARD(t_TYPE, value));
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value_or(
                                                             t_TYPE&& value) &&
{
    typedef typename bsl::remove_volatile<t_EXPECTED_TYPE>::type Value;

    if (has_value()) {
        return std::move(bsl::get<0>(content()));
    }
    return static_cast<Value>(std::forward<t_TYPE>(value));
}
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
t_ERROR_TYPE
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error_or(
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) error) const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(BSLS_COMPILERFEATURES_FORWARD(t_TYPE,
                                                                       error));
    }
    return bsl::get<1>(content());
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
t_ERROR_TYPE
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::error_or(
                                                             t_TYPE&& error) &&
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error));
    }
    return std::move(bsl::get<1>(content()));
}
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value()
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                                      bsl::as_const(error())));
    }

    return bsl::get<0>(content());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value() const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                                      bsl::as_const(error())));
    }

    return bsl::get<0>(content());
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value() &&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                              std::move(*this).error()));
    }

    return std::move(bsl::get<0>(content()));
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::value()
    const&&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                              std::move(*this).error()));
    }

    return std::move(bsl::get<0>(content()));
}
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    unchecked_value()
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        &
#endif
{
    BSLS_ASSERT_OPT(has_value());

    return bsl::get<0>(content());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    unchecked_value() const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        &
#endif
{
    BSLS_ASSERT_OPT(has_value());

    return bsl::get<0>(content());
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    unchecked_value() &&
{
    BSLS_ASSERT_OPT(has_value());

    return std::move(bsl::get<0>(content()));
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::
    unchecked_value() const&&
{
    BSLS_ASSERT_OPT(has_value());

    return std::move(bsl::get<0>(content()));
}
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE *
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator->()
    const
{
    return BSLS_UTIL_ADDRESSOF(unchecked_value());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE *
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator->()
{
    return BSLS_UTIL_ADDRESSOF(unchecked_value());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator*()
    const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        &
#endif
{
    return unchecked_value();
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator*()
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
&
#endif
{
    return unchecked_value();
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator*()
    const&&
{
    return std::move(*this).unchecked_value();
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, t_USES_BSLMA>::operator*() &&
{
    return std::move(*this).unchecked_value();
}
#endif

// ----------------------------------------
#ifdef BSLSTL_EXPECTED_HAS_UNION_STORAGE
// class Expected_Base<t_EXP, t_ERR, false>
// ----------------------------------------

// PRIVATE MANIPULATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::destroyActive()
{
    if (d_hasValue) {
        Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
    }
    else {
        Expected_DestroyAt(Expected_AddressOf(d_storage.d_error));
    }
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitValueImp(
                                                bsl::integral_constant<int, 0>,
                                                t_ARGS&&... args)
{
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_error));
    Expected_ConstructValue(d_storage, std::forward<t_ARGS>(args)...);
    d_hasValue = true;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitValueImp(
                                                bsl::integral_constant<int, 1>,
                                                t_ARGS&&... args)
{
    // Build the replacement first; if that throws, `*this` is untouched.
    t_EXPECTED_TYPE tmp(std::forward<t_ARGS>(args)...);
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_error));
    Expected_ConstructValue(d_storage, std::move(tmp));
    d_hasValue = true;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitValueImp(
                                                bsl::integral_constant<int, 2>,
                                                t_ARGS&&... args)
{
    // `t_EXPECTED_TYPE`'s move may throw, so -- as guaranteed by the
    // constraints on every caller -- `t_ERROR_TYPE`'s must not: stash the
    // error and put it back if constructing the value throws.
    t_ERROR_TYPE tmp(std::move(d_storage.d_error));
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_error));
    BSLS_TRY {
        Expected_ConstructValue(d_storage, std::forward<t_ARGS>(args)...);
        d_hasValue = true;
    }
    BSLS_CATCH(...) {
        Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                             std::move(tmp));
        BSLS_RETHROW;                                                  // THROW
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitValue(
                                                              t_ARGS&&... args)
{
    BSLS_ASSERT(!d_hasValue);

    reinitValueImp(Expected_ReinitStrategy<t_EXPECTED_TYPE, t_ARGS...>(),
                   std::forward<t_ARGS>(args)...);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitErrorImp(
                                                bsl::integral_constant<int, 0>,
                                                t_ARGS&&... args)
{
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
    Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                         std::forward<t_ARGS>(args)...);
    d_hasValue = false;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitErrorImp(
                                                bsl::integral_constant<int, 1>,
                                                t_ARGS&&... args)
{
    t_ERROR_TYPE tmp(std::forward<t_ARGS>(args)...);
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
    Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                         std::move(tmp));
    d_hasValue = false;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitErrorImp(
                                                bsl::integral_constant<int, 2>,
                                                t_ARGS&&... args)
{
    t_EXPECTED_TYPE tmp(std::move(d_storage.d_value));
    Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
    BSLS_TRY {
        Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                             std::forward<t_ARGS>(args)...);
        d_hasValue = false;
    }
    BSLS_CATCH(...) {
        Expected_ConstructValue(d_storage, std::move(tmp));
        BSLS_RETHROW;                                                  // THROW
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::reinitError(
                                                              t_ARGS&&... args)
{
    BSLS_ASSERT(d_hasValue);

    reinitErrorImp(Expected_ReinitStrategy<t_ERROR_TYPE, t_ARGS...>(),
                   std::forward<t_ARGS>(args)...);
}
#endif

// CREATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base()
: d_storage(bsl::in_place_index_t<0>())
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                          bsl::allocator_arg_t,
                                                          AllocType)
: d_storage(bsl::in_place_index_t<0>())
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                 const Expected_Base& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)))
#endif
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(original).d_hasValue)
{
    if (d_hasValue) {
        Expected_ConstructValue(
                           d_storage,
                           BSLSTL_EXPECTED_ACCESS(original).d_storage.d_value);
    }
    else {
        Expected_ConstructAt(
                           Expected_AddressOf(d_storage.d_error),
                           BSLSTL_EXPECTED_ACCESS(original).d_storage.d_error);
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                 bsl::allocator_arg_t,
                                                 AllocType,
                                                 const Expected_Base& original)
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(original).d_hasValue)
{
    if (d_hasValue) {
        Expected_ConstructValue(
                           d_storage,
                           BSLSTL_EXPECTED_ACCESS(original).d_storage.d_value);
    }
    else {
        Expected_ConstructAt(
                           Expected_AddressOf(d_storage.d_error),
                           BSLSTL_EXPECTED_ACCESS(original).d_storage.d_error);
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                      Expected_Base&& original)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             !(BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE,
                                                               true) &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)))
#endif
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(original).d_hasValue)
{
    if (d_hasValue) {
        Expected_ConstructValue(
                d_storage,
                std::move(BSLSTL_EXPECTED_ACCESS(original).d_storage.d_value));
    }
    else {
        Expected_ConstructAt(
                Expected_AddressOf(d_storage.d_error),
                std::move(BSLSTL_EXPECTED_ACCESS(original).d_storage.d_error));
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                      bsl::allocator_arg_t,
                                                      AllocType,
                                                      Expected_Base&& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(original).d_hasValue)
{
    if (d_hasValue) {
        Expected_ConstructValue(
                d_storage,
                std::move(BSLSTL_EXPECTED_ACCESS(original).d_storage.d_value));
    }
    else {
        Expected_ConstructAt(
                Expected_AddressOf(d_storage.d_error),
                std::move(BSLSTL_EXPECTED_ACCESS(original).d_storage.d_error));
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                 const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(other).has_value())
{
    if (d_hasValue) {
        Expected_ConstructValue(d_storage, *BSLSTL_EXPECTED_ACCESS(other));
    }
    else {
        Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                             BSLSTL_EXPECTED_ACCESS(other).error());
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                 bsl::allocator_arg_t,
                 AllocType,
                 const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other)
: Expected_Base(other)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>&& other)
: d_storage()
, d_hasValue(BSLSTL_EXPECTED_ACCESS(other).has_value())
{
    if (d_hasValue) {
        Expected_ConstructValue(d_storage,
                                BloombergLP::bslmf::MovableRefUtil::move(
                                              *BSLSTL_EXPECTED_ACCESS(other)));
    }
    else {
        Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                             BloombergLP::bslmf::MovableRefUtil::move(
                                       BSLSTL_EXPECTED_ACCESS(other).error()));
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                      bsl::allocator_arg_t,
                      AllocType,
                      expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>&& other)
: Expected_Base(BloombergLP::bslmf::MovableRefUtil::move(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE, class>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                               t_VALUE&& value)
: d_storage(bsl::in_place_index_t<0>(), std::forward<t_VALUE>(value))
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                          bsl::allocator_arg_t,
                                                          AllocType,
                                                          t_VALUE&& value)
: d_storage(bsl::in_place_index_t<0>(), std::forward<t_VALUE>(value))
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                   const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_storage(bsl::in_place_index_t<1>(), BSLSTL_EXPECTED_ACCESS(error).error())
, d_hasValue(false)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                   bsl::allocator_arg_t,
                                   AllocType,
                                   const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_storage(bsl::in_place_index_t<1>(), BSLSTL_EXPECTED_ACCESS(error).error())
, d_hasValue(false)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_storage(bsl::in_place_index_t<1>(),
            BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
, d_hasValue(false)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
         bsl::allocator_arg_t,
         AllocType,
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_storage(bsl::in_place_index_t<1>(),
            BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
, d_hasValue(false)
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                              bsl::in_place_t,
                                                              t_ARGS&&... args)
: d_storage(bsl::in_place_index_t<0>(), std::forward<t_ARGS>(args)...)
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                          bsl::allocator_arg_t,
                                                          AllocType,
                                                          bsl::in_place_t,
                                                          t_ARGS&&... args)
: d_storage(bsl::in_place_index_t<0>(), std::forward<t_ARGS>(args)...)
, d_hasValue(true)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                  bsl::in_place_t,
                                  std::initializer_list<t_INIT_LIST_TYPE> il,
                                  t_ARGS&&...                             args)
: d_storage(bsl::in_place_index_t<0>(), il, std::forward<t_ARGS>(args)...)
, d_hasValue(true)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                  bsl::allocator_arg_t,
                                  AllocType,
                                  bsl::in_place_t,
                                  std::initializer_list<t_INIT_LIST_TYPE> il,
                                  t_ARGS&&...                             args)
: d_storage(bsl::in_place_index_t<0>(), il, std::forward<t_ARGS>(args)...)
, d_hasValue(true)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                              unexpect_t,
                                                              t_ARGS&&... args)
: d_storage(bsl::in_place_index_t<1>(), std::forward<t_ARGS>(args)...)
, d_hasValue(false)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                                          bsl::allocator_arg_t,
                                                          AllocType,
                                                          unexpect_t,
                                                          t_ARGS&&... args)
: d_storage(bsl::in_place_index_t<1>(), std::forward<t_ARGS>(args)...)
, d_hasValue(false)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                  unexpect_t,
                                  std::initializer_list<t_INIT_LIST_TYPE> il,
                                  t_ARGS&&...                             args)
: d_storage(bsl::in_place_index_t<1>(), il, std::forward<t_ARGS>(args)...)
, d_hasValue(false)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::Expected_Base(
                                  bsl::allocator_arg_t,
                                  AllocType,
                                  unexpect_t,
                                  std::initializer_list<t_INIT_LIST_TYPE> il,
                                  t_ARGS&&...                             args)
: d_storage(bsl::in_place_index_t<1>(), il, std::forward<t_ARGS>(args)...)
, d_hasValue(false)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// The destructor is defined inside `namespace bsl`: ISO C++ looks up the name
// after `::~` in the scope of the name before it, and `-pedantic` rejects
// `bsl::Expected_Base<...>::~Expected_Base` at global scope.
namespace bsl {

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20
    Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::~Expected_Base()
{
    destroyActive();
}

}  // close namespace bsl

// MANIPULATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>&
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator=(
                                                      const Expected_Base& rhs)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
             bsl::is_copy_constructible<t_EXPECTED_TYPE>::value &&
             BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (BSLSTL_EXPECTED_ACCESS(rhs).d_hasValue) {
        if (d_hasValue) {
            d_storage.d_value = BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_value;
        }
        else {
            reinitValue(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_value);
        }
    }
    else {
        if (d_hasValue) {
            reinitError(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_error);
        }
        else {
            d_storage.d_error = BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_error;
        }
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>&
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator=(
                                                           Expected_Base&& rhs)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value&&
                    BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_EXPECTED_TYPE,
                                                               true) &&
                bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value &&
                BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
             (bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (BSLSTL_EXPECTED_ACCESS(rhs).d_hasValue) {
        if (d_hasValue) {
            d_storage.d_value =
                      std::move(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_value);
        }
        else {
            reinitValue(
                     std::move(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_value));
        }
    }
    else {
        if (d_hasValue) {
            reinitError(
                     std::move(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_error));
        }
        else {
            d_storage.d_error =
                      std::move(BSLSTL_EXPECTED_ACCESS(rhs).d_storage.d_error);
        }
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_ARG>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    !bsl::is_same<bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>,
                  typename bsl::remove_cvref<t_ARG>::type>::value &&
        !bsl::Unexpected_IsBslUnexpected<
            typename bsl::remove_cvref<t_ARG>::type>::value &&
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
        bsl::Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
        (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator=(
                                                                   t_ARG&& rhs)
{
    if (d_hasValue) {
        d_storage.d_value = std::forward<t_ARG>(rhs);
    }
    else {
        reinitValue(std::forward<t_ARG>(rhs));
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                     const t_OTHER_ERROR_TYPE&,
                                     true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      const t_OTHER_ERROR_TYPE&,
                                      true) &&
        (bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             const t_OTHER_ERROR_TYPE&>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator=(
                                const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs)
{
    if (d_hasValue) {
        reinitError(BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    else {
        d_storage.d_error = BSLSTL_EXPECTED_ACCESS(rhs).error();
    }
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE, t_OTHER_ERROR_TYPE, true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      t_OTHER_ERROR_TYPE,
                                      true) &&
        (bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             t_OTHER_ERROR_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator=(
                                     bsl::unexpected<t_OTHER_ERROR_TYPE>&& rhs)
{
    if (d_hasValue) {
        reinitError(BloombergLP::bslmf::MovableRefUtil::move(
                                         BSLSTL_EXPECTED_ACCESS(rhs).error()));
    }
    else {
        d_storage.d_error = BloombergLP::bslmf::MovableRefUtil::move(
                                          BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    return *this;
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    bsl::Expected_IsNothrowConstructible<t_EXPECTED_TYPE, t_ARGS...>::value,
    t_EXPECTED_TYPE&>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::
    emplace(t_ARGS&&... args) BSLS_KEYWORD_NOEXCEPT
{
    destroyActive();
    Expected_ConstructValue(d_storage, std::forward<t_ARGS>(args)...);
    d_hasValue = true;
    return d_storage.d_value;
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
    typename bsl::enable_if<bsl::Expected_IsNothrowConstructible<
                                t_EXPECTED_TYPE,
                                std::initializer_list<t_INIT_LIST_TYPE>&,
                                t_ARGS...>::value,
                            t_EXPECTED_TYPE&>::type
    bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::emplace(
                                  std::initializer_list<t_INIT_LIST_TYPE> il,
                                  t_ARGS&&...                             args)
                    BSLS_KEYWORD_NOEXCEPT
{
    destroyActive();
    Expected_ConstructValue(d_storage, il, std::forward<t_ARGS>(args)...);
    d_hasValue = true;
    return d_storage.d_value;
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::swap(
                                                          Expected_Base& other)
{
    using std::swap;

    if (d_hasValue == BSLSTL_EXPECTED_ACCESS(other).d_hasValue) {
        if (d_hasValue) {
            swap(d_storage.d_value,
                 BSLSTL_EXPECTED_ACCESS(other).d_storage.d_value);
        }
        else {
            swap(d_storage.d_error,
                 BSLSTL_EXPECTED_ACCESS(other).d_storage.d_error);
        }
        return;                                                       // RETURN
    }

    if (!d_hasValue) {
        BSLSTL_EXPECTED_ACCESS(other).swap(*this);
        return;                                                       // RETURN
    }

    // `*this` holds a value and `other` holds an error.  Follow
    // [expected.object.swap]: move whichever alternative has a non-throwing
    // move into a temporary first, so that a throwing move leaves both
    // operands in their original states.
    swapMixedImp(
               other,
               bsl::integral_constant<
                   bool,
                   bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value>());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::swapMixedImp(
                                                          Expected_Base& other,
                                                          bsl::true_type)
{
    Storage& otherStorage = BSLSTL_EXPECTED_ACCESS(other).d_storage;
    {
        t_ERROR_TYPE tmp(std::move(otherStorage.d_error));
        Expected_DestroyAt(Expected_AddressOf(otherStorage.d_error));
        BSLS_TRY {
            Expected_ConstructValue(otherStorage,
                                    std::move(d_storage.d_value));
        }
        BSLS_CATCH(...) {
            Expected_ConstructAt(Expected_AddressOf(otherStorage.d_error),
                                 std::move(tmp));
            BSLS_RETHROW;                                              // THROW
        }
        Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
        Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                             std::move(tmp));
    }
    d_hasValue                               = false;
    BSLSTL_EXPECTED_ACCESS(other).d_hasValue = true;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP20 void
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::swapMixedImp(
                                                          Expected_Base& other,
                                                          bsl::false_type)
{
    Storage& otherStorage = BSLSTL_EXPECTED_ACCESS(other).d_storage;
    {
        t_EXPECTED_TYPE tmp(std::move(d_storage.d_value));
        Expected_DestroyAt(Expected_AddressOf(d_storage.d_value));
        BSLS_TRY {
            Expected_ConstructAt(Expected_AddressOf(d_storage.d_error),
                                 std::move(otherStorage.d_error));
        }
        BSLS_CATCH(...) {
            Expected_ConstructValue(d_storage, std::move(tmp));
            BSLS_RETHROW;                                              // THROW
        }
        Expected_DestroyAt(Expected_AddressOf(otherStorage.d_error));
        Expected_ConstructValue(otherStorage, std::move(tmp));
    }

    d_hasValue                               = false;
    BSLSTL_EXPECTED_ACCESS(other).d_hasValue = true;
}

// ACCESSORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bool
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::has_value() const
    BSLS_KEYWORD_NOEXCEPT
{
    return d_hasValue;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error() &
{
    BSLS_ASSERT_OPT(!has_value());

    return d_storage.d_error;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error() const&
{
    BSLS_ASSERT_OPT(!has_value());

    return d_storage.d_error;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error() &&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(d_storage.d_error);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error() const&&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(d_storage.d_error);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value_or(
                                                         t_TYPE&& value) const&
{
    typedef typename bsl::remove_volatile<t_EXPECTED_TYPE>::type Value;

    if (has_value()) {
        return d_storage.d_value;                                     // RETURN
    }
    return static_cast<Value>(std::forward<t_TYPE>(value));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::remove_volatile<t_EXPECTED_TYPE>::type
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value_or(
                                                             t_TYPE&& value) &&
{
    typedef typename bsl::remove_volatile<t_EXPECTED_TYPE>::type Value;

    if (has_value()) {
        return std::move(d_storage.d_value);                          // RETURN
    }
    return static_cast<Value>(std::forward<t_TYPE>(value));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error_or(
                                                         t_TYPE&& error) const&
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error));
                                                                      // RETURN
    }
    return d_storage.d_error;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::error_or(
                                                             t_TYPE&& error) &&
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error));
                                                                      // RETURN
    }
    return std::move(d_storage.d_error);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value() &
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                                      bsl::as_const(error())));
    }

    return d_storage.d_value;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value() const&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                                      bsl::as_const(error())));
    }

    return d_storage.d_value;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value() &&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                              std::move(*this).error()));
    }

    return std::move(d_storage.d_value);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::value() const&&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                              std::move(*this).error()));
    }

    return std::move(d_storage.d_value);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::unchecked_value() &
{
    BSLS_ASSERT_OPT(has_value());

    return d_storage.d_value;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::unchecked_value()
    const&
{
    BSLS_ASSERT_OPT(has_value());

    return d_storage.d_value;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::unchecked_value() &&
{
    BSLS_ASSERT_OPT(has_value());

    return std::move(d_storage.d_value);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::unchecked_value()
    const&&
{
    BSLS_ASSERT_OPT(has_value());

    return std::move(d_storage.d_value);
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE *
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator->() const
{
    return Expected_AddressOf(unchecked_value());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE *
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator->()
{
    return Expected_AddressOf(unchecked_value());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator*() const&
{
    return unchecked_value();
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator*() &
{
    return unchecked_value();
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator*() const&&
{
    return std::move(*this).unchecked_value();
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_EXPECTED_TYPE&&
bsl::Expected_Base<t_EXPECTED_TYPE, t_ERROR_TYPE, false>::operator*() &&
{
    return std::move(*this).unchecked_value();
}
#endif  // BSLSTL_EXPECTED_HAS_UNION_STORAGE

                          // -----------------------
                          // class Expected_VoidBase
                          // -----------------------

// CREATORS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase()
    BSLS_KEYWORD_NOEXCEPT
: d_errorProxy()
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                                          bsl::allocator_arg_t,
                                                          AllocType allocator)
: d_errorProxy(bsl::allocator_arg, allocator)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                             const Expected_VoidBase& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                              true))
#endif
: d_errorProxy(BSLSTL_EXPECTED_ACCESS(original).d_errorProxy)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                                  Expected_VoidBase&& original)
#else
                    BloombergLP::bslmf::MovableRef<Expected_VoidBase> original)
#endif
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             !BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                              true))
#endif
: d_errorProxy(BloombergLP::bslmf::MovableRefUtil::move(
                                BSLSTL_EXPECTED_ACCESS(original).d_errorProxy))
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                                bsl::allocator_arg_t,
                                                AllocType            allocator,
                                             const Expected_VoidBase& original)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               BSLSTL_EXPECTED_ACCESS(original).d_errorProxy)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                       bsl::allocator_arg_t,
                       AllocType                                     allocator,
                    BloombergLP::bslmf::MovableRef<Expected_VoidBase> original)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               BloombergLP::bslmf::MovableRefUtil::move(
                                BSLSTL_EXPECTED_ACCESS(original).d_errorProxy))
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                       const expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE>& other)
: d_errorProxy()
{
    BSLMF_ASSERT(bsl::is_void<t_OTHER_TYPE>::value);

    if (!BSLSTL_EXPECTED_ACCESS(other).has_value()) {
        d_errorProxy.emplace(BSLSTL_EXPECTED_ACCESS(other).error());
    }
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
            bsl::allocator_arg_t,
            AllocType                                         allocator,
            const expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE>& other)
: d_errorProxy(bsl::allocator_arg, allocator)
{
    BSLMF_ASSERT(bsl::is_void<t_OTHER_TYPE>::value);

    if (!BSLSTL_EXPECTED_ACCESS(other).has_value()) {
        d_errorProxy.emplace(BSLSTL_EXPECTED_ACCESS(other).error());
    }
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
    BloombergLP::bslmf::MovableRef<expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE> >
        other)
: d_errorProxy()
{
    BSLMF_ASSERT(bsl::is_void<t_OTHER_TYPE>::value);

    if (!BSLSTL_EXPECTED_ACCESS(other).has_value()) {
        d_errorProxy.emplace(BloombergLP::bslmf::MovableRefUtil::move(
                                       BSLSTL_EXPECTED_ACCESS(other).error()));
    }
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
    bsl::allocator_arg_t,
    AllocType allocator,
    BloombergLP::bslmf::MovableRef<expected<t_OTHER_TYPE, t_OTHER_ERROR_TYPE> >
        other)
: d_errorProxy(bsl::allocator_arg, allocator)
{
    BSLMF_ASSERT(bsl::is_void<t_OTHER_TYPE>::value);

    if (!BSLSTL_EXPECTED_ACCESS(other).has_value()) {
        d_errorProxy.emplace(BloombergLP::bslmf::MovableRefUtil::move(
                                       BSLSTL_EXPECTED_ACCESS(other).error()));
    }
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                   const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_errorProxy(bsl::in_place, BSLSTL_EXPECTED_ACCESS(error).error())
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                               bsl::allocator_arg_t,
                               AllocType                             allocator,
                               const unexpected<t_OTHER_ERROR_TYPE>& error)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               bsl::in_place,
               BSLSTL_EXPECTED_ACCESS(error).error())
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
         BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_errorProxy(bsl::in_place,
               BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
     bsl::allocator_arg_t,
     AllocType                                               allocator,
     BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               bsl::in_place,
               BloombergLP::bslmf::MovableRefUtil::move(
                                        BSLSTL_EXPECTED_ACCESS(error).error()))
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                                               bsl::in_place_t)
: d_errorProxy()
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                                                          bsl::allocator_arg_t,
                                                          AllocType allocator,
                                                          bsl::in_place_t)
: d_errorProxy(bsl::allocator_arg, allocator)
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                             unexpect_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(bsl::in_place, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             unexpect_t,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               bsl::in_place,
               BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                             unexpect_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(bsl::in_place,
               il,
               BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::Expected_VoidBase(
                             bsl::allocator_arg_t,
                             AllocType allocator,
                             unexpect_t,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
: d_errorProxy(bsl::allocator_arg,
               allocator,
               bsl::in_place,
               il,
               BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#endif

// MANIPULATORS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::operator=(
                                                  const Expected_VoidBase& rhs)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
{
    d_errorProxy = BSLSTL_EXPECTED_ACCESS(rhs).d_errorProxy;
    return *this;
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::operator=(
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    Expected_VoidBase&& rhs)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BloombergLP::bslmf::MovableRef<Expected_VoidBase> rhs)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
            bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value&&
                BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true))
#endif
{
    d_errorProxy = BloombergLP::bslmf::MovableRefUtil::move(
                                     BSLSTL_EXPECTED_ACCESS(rhs).d_errorProxy);
    return *this;
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                     const t_OTHER_ERROR_TYPE&,
                                     true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      const t_OTHER_ERROR_TYPE&,
                                      true),
    bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>&>::type
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::operator=(
                                const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs)
{
    // Note that, if `emplace` throws, `d_errorProxy` is left disengaged, i.e.
    // `*this` remains in the value state, which is what
    // [expected.void.assign] requires.
    if (!d_errorProxy.has_value()) {
        d_errorProxy.emplace(BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    else {
        *d_errorProxy = BSLSTL_EXPECTED_ACCESS(rhs).error();
    }
    return *this;
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE, t_OTHER_ERROR_TYPE, true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&, t_OTHER_ERROR_TYPE, true),
    bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>&>::type
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::operator=(
      BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>) rhs)
{
    if (!d_errorProxy.has_value()) {
        d_errorProxy.emplace(BloombergLP::bslmf::MovableRefUtil::move(
                                         BSLSTL_EXPECTED_ACCESS(rhs).error()));
    }
    else {
        *d_errorProxy = BloombergLP::bslmf::MovableRefUtil::move(
                                          BSLSTL_EXPECTED_ACCESS(rhs).error());
    }
    return *this;
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::emplace()
                                                          BSLS_KEYWORD_NOEXCEPT
{
    d_errorProxy.reset();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::swap(
                                                      Expected_VoidBase& other)
{
    BSLS_ASSERT(Expected_SameAllocator(
                              *this,
                              BSLSTL_EXPECTED_ACCESS(other),
                              bsl::integral_constant<bool, t_USES_BSLMA>()));

    d_errorProxy.swap(BSLSTL_EXPECTED_ACCESS(other).d_errorProxy);
}

// ACCESSORS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
typename bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::AllocType
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::get_allocator() const
    BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.get_allocator();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bool
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::has_value() const
    BSLS_KEYWORD_NOEXCEPT
{
    return !d_errorProxy.has_value();
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::operator*() const
{
    BSLS_ASSERT_OPT(has_value());
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error()
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    &
#endif
{
    BSLS_ASSERT_OPT(!has_value());

    return *d_errorProxy;
}

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error() const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    &
#endif
{
    BSLS_ASSERT_OPT(!has_value());

    return *d_errorProxy;
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE&&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error() &&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(*d_errorProxy);
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 const t_ERROR_TYPE&&
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error() const&&
{
    BSLS_ASSERT_OPT(!has_value());

    return std::move(*d_errorProxy);
}
#endif

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error_or(
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_TYPE) error) const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    &
#endif
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(BSLS_COMPILERFEATURES_FORWARD(t_TYPE,
                                                                       error));
                                                                      // RETURN
    }
    return *d_errorProxy;
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
template <class t_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 t_ERROR_TYPE
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::error_or(
                                                             t_TYPE&& error) &&
{
    if (has_value()) {
        return static_cast<t_ERROR_TYPE>(std::forward<t_TYPE>(error));
                                                                      // RETURN
    }
    return std::move(*d_errorProxy);
}
#endif

template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::value() const
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    &
#endif
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                                      bsl::as_const(error())));
    }
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE, bool t_USES_BSLMA>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::Expected_VoidBase<t_ERROR_TYPE, t_USES_BSLMA>::value() &&
{
    if (!has_value()) {
        BSLS_THROW(bad_expected_access<t_ERROR_TYPE>(                 // THROW
                                              std::move(*this).error()));
    }
}
#endif

                               // --------------
                               // class expected
                               // --------------

// CREATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected()
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(bsl::is_void<t_EXPECTED_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(bsl::is_void<t_EXPECTED_TYPE>::value ||
             BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(t_EXPECTED_TYPE, true))
#endif
: Base()
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(bsl::allocator_arg_t,
                                                       AllocType allocator)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(bsl::is_void<t_EXPECTED_TYPE>::value ||
             BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE(t_EXPECTED_TYPE, true))
#endif
: Base(bsl::allocator_arg, allocator)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                                                      const expected& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(k_VALUE_IS_COPY_CONSTRUCTIBLE &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             !(k_VALUE_IS_TRIVIALLY_COPY_CONSTRUCTIBLE &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)))
#endif
: Base(static_cast<const Base&>(original))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    expected&& original)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BloombergLP::bslmf::MovableRef<expected> original)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                   k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(k_VALUE_IS_MOVE_CONSTRUCTIBLE &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             !(k_VALUE_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE &&
               BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE,
                                                               true)))
#endif
: Base(BloombergLP::bslmf::MovableRefUtil::move(
                         static_cast<Base&>(BSLSTL_EXPECTED_ACCESS(original))))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                                                     bsl::allocator_arg_t,
                                                     AllocType       allocator,
                                                     const expected& original)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(k_VALUE_IS_COPY_CONSTRUCTIBLE &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
: Base(bsl::allocator_arg, allocator, static_cast<const Base&>(original))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(bsl::allocator_arg_t,
                                                       AllocType  allocator,
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                                       expected&& original)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
                                                        BloombergLP::bslmf::
                                                            MovableRef<
                                                                expected>
                                                                original)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(k_VALUE_IS_MOVE_CONSTRUCTIBLE &&
             BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true))
#endif
: Base(bsl::allocator_arg,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(
                         static_cast<Base&>(BSLSTL_EXPECTED_ACCESS(original))))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
             BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&))
: Base(other)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
             BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&))
: Base(other)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
             BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&))
: Base(bsl::allocator_arg, allocator, other)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
             bsl::allocator_arg_t,
             AllocType                                               allocator,
             const expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>& other,
             typename bsl::enable_if<
                 bsl::Expected_ConstructsFromExpected<
                     t_EXPECTED_TYPE,
                     t_ERROR_TYPE,
                     typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                     const t_OTHER_ERROR_TYPE&>::value,
                 BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
             BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(
                 t_EXPECTED_TYPE,
                 t_ERROR_TYPE,
                 typename bsl::Expected_ConstRef<t_OTHER_VALUE_TYPE>::type,
                 const t_OTHER_ERROR_TYPE&))
: Base(bsl::allocator_arg, allocator, other)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
       BSLMF_MOVABLEREF_DEDUCE(
           expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
       typename bsl::enable_if<
           bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                t_ERROR_TYPE,
                                                t_OTHER_VALUE_TYPE,
                                                t_OTHER_ERROR_TYPE>::value,
           BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
       BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_OTHER_VALUE_TYPE,
                                                           t_OTHER_ERROR_TYPE))
: Base(BloombergLP::bslmf::MovableRefUtil::move(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
    BSLMF_MOVABLEREF_DEDUCE(
        expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
    typename bsl::enable_if<
        bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                             t_ERROR_TYPE,
                                             t_OTHER_VALUE_TYPE,
                                             t_OTHER_ERROR_TYPE>::value,
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_OTHER_VALUE_TYPE,
                                                           t_OTHER_ERROR_TYPE))
: Base(BloombergLP::bslmf::MovableRefUtil::move(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
       bsl::allocator_arg_t,
       AllocType allocator,
       BSLMF_MOVABLEREF_DEDUCE(
           expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
       typename bsl::enable_if<
           bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                                t_ERROR_TYPE,
                                                t_OTHER_VALUE_TYPE,
                                                t_OTHER_ERROR_TYPE>::value,
           BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
       BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_OTHER_VALUE_TYPE,
                                                           t_OTHER_ERROR_TYPE))
: Base(bsl::allocator_arg,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_VALUE_TYPE, class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
    bsl::allocator_arg_t,
    AllocType allocator,
    BSLMF_MOVABLEREF_DEDUCE(
        expected<t_OTHER_VALUE_TYPE, t_OTHER_ERROR_TYPE>) other,
    typename bsl::enable_if<
        bsl::Expected_ConstructsFromExpected<t_EXPECTED_TYPE,
                                             t_ERROR_TYPE,
                                             t_OTHER_VALUE_TYPE,
                                             t_OTHER_ERROR_TYPE>::value,
        BloombergLP::bslstl::Expected_ExpNoSuchType>::type,
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED(t_EXPECTED_TYPE,
                                                           t_ERROR_TYPE,
                                                           t_OTHER_VALUE_TYPE,
                                                           t_OTHER_ERROR_TYPE))
: Base(bsl::allocator_arg,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(other))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
        BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
        BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                        t_ERROR_TYPE,
                                                        t_VALUE),
        BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE, t_VALUE))
: Base(BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
     BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
     BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                     t_ERROR_TYPE,
                                                     t_VALUE),
     BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE, t_VALUE))
: Base(BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
        bsl::allocator_arg_t,
        AllocType                                  allocator,
        BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
        BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                        t_ERROR_TYPE,
                                                        t_VALUE),
        BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE, t_VALUE))
: Base(bsl::allocator_arg,
       allocator,
       BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_VALUE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
     bsl::allocator_arg_t,
     AllocType                                  allocator,
     BSLS_COMPILERFEATURES_FORWARD_REF(t_VALUE) value,
     BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE(t_EXPECTED_TYPE,
                                                     t_ERROR_TYPE,
                                                     t_VALUE),
     BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_EXPECTED_TYPE, t_VALUE))
: Base(bsl::allocator_arg,
       allocator,
       BSLS_COMPILERFEATURES_FORWARD(t_VALUE, value))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
       const unexpected<t_OTHER_ERROR_TYPE>& error,
       BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                            const t_OTHER_ERROR_TYPE&),
       BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&))
: Base(error)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
    const unexpected<t_OTHER_ERROR_TYPE>& error,
    BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&),
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&))
: Base(error)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
       bsl::allocator_arg_t,
       AllocType                             allocator,
       const unexpected<t_OTHER_ERROR_TYPE>& error,
       BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                            const t_OTHER_ERROR_TYPE&),
       BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&))
: Base(bsl::allocator_arg, allocator, error)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
    bsl::allocator_arg_t,
    AllocType                             allocator,
    const unexpected<t_OTHER_ERROR_TYPE>& error,
    BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE,
                                         const t_OTHER_ERROR_TYPE&),
    BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                    const t_OTHER_ERROR_TYPE&))
: Base(bsl::allocator_arg, allocator, error)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
        BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE, t_OTHER_ERROR_TYPE),
        BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                     t_OTHER_ERROR_TYPE))
: Base(BloombergLP::bslmf::MovableRefUtil::move(error))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
        BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
        BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE, t_OTHER_ERROR_TYPE),
        BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                        t_OTHER_ERROR_TYPE))
: Base(BloombergLP::bslmf::MovableRefUtil::move(error))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
     bsl::allocator_arg_t,
     AllocType                                               allocator,
     BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
     BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE, t_OTHER_ERROR_TYPE),
     BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                  t_OTHER_ERROR_TYPE))
: Base(bsl::allocator_arg,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(error))
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
     bsl::allocator_arg_t,
     AllocType                                               allocator,
     BSLMF_MOVABLEREF_DEDUCE(unexpected<t_OTHER_ERROR_TYPE>) error,
     BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS(t_ERROR_TYPE, t_OTHER_ERROR_TYPE),
     BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT(t_ERROR_TYPE,
                                                     t_OTHER_ERROR_TYPE))
: Base(bsl::allocator_arg,
       allocator,
       BloombergLP::bslmf::MovableRefUtil::move(error))
{
}

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                             bsl::in_place_t                              tag,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<t_EXPECTED_TYPE,
                                           t_ARGS...>::value)
#endif
: Base(tag, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t                              tag,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<t_EXPECTED_TYPE,
                                           t_ARGS...>::value)
#endif
: Base(bsl::allocator_arg,
       allocator,
       tag,
       BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                             bsl::in_place_t                              tag,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<
                 t_EXPECTED_TYPE,
                 std::initializer_list<t_INIT_LIST_TYPE>&,
                 t_ARGS...>::value)
#endif
: Base(tag, il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        bsl::in_place_t                              tag,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<
                 t_EXPECTED_TYPE,
                 std::initializer_list<t_INIT_LIST_TYPE>&,
                 t_ARGS...>::value)
#endif
: Base(bsl::allocator_arg,
       allocator,
       tag,
       il,
       BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                             unexpect_t                                   tag,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<t_ERROR_TYPE,
                                           t_ARGS...>::value)
#endif
: Base(tag, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t                                   tag,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<t_ERROR_TYPE,
                                           t_ARGS...>::value)
#endif
: Base(bsl::allocator_arg,
       allocator,
       tag,
       BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                             unexpect_t                                   tag,
                             std::initializer_list<t_INIT_LIST_TYPE>      il,
                             BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<
                 t_ERROR_TYPE,
                 std::initializer_list<t_INIT_LIST_TYPE>&,
                 t_ARGS...>::value)
#endif
: Base(tag, il, BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_INIT_LIST_TYPE, class... t_ARGS>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::expected(
                        bsl::allocator_arg_t,
                        AllocType                                    allocator,
                        unexpect_t                                   tag,
                        std::initializer_list<t_INIT_LIST_TYPE>      il,
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_ARGS)... args)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_InPlaceConstructible<
                 t_ERROR_TYPE,
                 std::initializer_list<t_INIT_LIST_TYPE>&,
                 t_ARGS...>::value)
#endif
: Base(bsl::allocator_arg,
       allocator,
       tag,
       il,
       BSLS_COMPILERFEATURES_FORWARD(t_ARGS, args)...)
{
}
#endif
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

// MANIPULATORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>&
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator=(const expected& rhs)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_ERROR_TYPE, true) &&
             bsl::is_copy_constructible<t_ERROR_TYPE>::value &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE(t_EXPECTED_TYPE, true)) &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              bsl::is_copy_constructible<t_EXPECTED_TYPE>::value) &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (this != &rhs) {
        static_cast<Base&>(*this) = static_cast<const Base&>(rhs);
    }

    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>&
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator=(
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    expected&& rhs)
#else  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    BloombergLP::bslmf::MovableRef<expected> rhs)
#endif  // BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS else
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
          k_VALUE_IS_NOTHROW_MOVE_CONSTRUCTIBLE&&
              k_VALUE_IS_NOTHROW_MOVE_ASSIGNABLE&&
                      bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value&&
                      BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE(t_ERROR_TYPE,
                                                                 true))
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_ERROR_TYPE, true) &&
             BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_ERROR_TYPE, true) &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE(t_EXPECTED_TYPE, true)) &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE(t_EXPECTED_TYPE, true)) &&
             (bsl::is_void<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value))
#endif
{
    if (this != &BSLSTL_EXPECTED_ACCESS(rhs)) {
        static_cast<Base&>(*this) = BloombergLP::bslmf::MovableRefUtil::move(
                              static_cast<Base&>(BSLSTL_EXPECTED_ACCESS(rhs)));
    }

    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_ARG>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    !bsl::is_void<t_EXPECTED_TYPE>::value &&
        !bsl::is_same<bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>,
                      typename bsl::remove_cvref<t_ARG>::type>::value &&
        !bsl::Unexpected_IsBslUnexpected<
            typename bsl::remove_cvref<t_ARG>::type>::value &&
        BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_EXPECTED_TYPE, t_ARG, true) &&
        bsl::Expected_IsRefAssignable<t_EXPECTED_TYPE, t_ARG>::value &&
        (bsl::Expected_IsNothrowBuild<t_EXPECTED_TYPE, t_ARG>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>&>::type
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator=(
                                  BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) rhs)
{
    static_cast<Base&>(*this) = BSLS_COMPILERFEATURES_FORWARD(t_ARG, rhs);
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE,
                                     const t_OTHER_ERROR_TYPE&,
                                     true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      const t_OTHER_ERROR_TYPE&,
                                      true) &&
        (bsl::is_void<t_EXPECTED_TYPE>::value ||
         bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             const t_OTHER_ERROR_TYPE&>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>&>::type
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator=(
                                const bsl::unexpected<t_OTHER_ERROR_TYPE>& rhs)
{
    static_cast<Base&>(*this) = rhs;
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_OTHER_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 typename bsl::enable_if<
    BSLSTL_EXPECTED_IS_CONSTRUCTIBLE(t_ERROR_TYPE, t_OTHER_ERROR_TYPE, true) &&
        BSLSTL_EXPECTED_IS_ASSIGNABLE(t_ERROR_TYPE&,
                                      t_OTHER_ERROR_TYPE,
                                      true) &&
        (bsl::is_void<t_EXPECTED_TYPE>::value ||
         bsl::Expected_IsNothrowBuild<
             t_ERROR_TYPE,
             t_OTHER_ERROR_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value ||
         bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value),
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>&>::type
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator=(
      BSLMF_MOVABLEREF_DEDUCE(bsl::unexpected<t_OTHER_ERROR_TYPE>) rhs)
{
    static_cast<Base&>(*this) = BloombergLP::bslmf::MovableRefUtil::move(rhs);
    return *this;
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14 void
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::swap(expected& other)
    BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
              (bsl::is_void<t_EXPECTED_TYPE>::value ||
               (BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(t_EXPECTED_TYPE, true) &&
                bsl::is_nothrow_move_constructible<t_EXPECTED_TYPE>::value)) &&
              BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE(t_ERROR_TYPE, true) &&
              bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
#ifdef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
    requires(Expected_SwapConstraint<t_EXPECTED_TYPE, t_ERROR_TYPE>::value)
#endif
{
#if defined(BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY) &&               \
    !defined(BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS)
    // Before C++20 the constraint cannot remove this non-template member from
    // overload resolution, so check it here.  Without it, a failed exchange of
    // a value with an error could not be undone.
    BSLMF_ASSERT((Expected_SwapConstraint<t_EXPECTED_TYPE,
                                          t_ERROR_TYPE>::value));
#endif
    Base::swap(static_cast<Base&>(other));
}

// ACCESSORS
template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::operator bool() const
    BSLS_KEYWORD_NOEXCEPT
{
    return this->has_value();
}

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

// Note that the monadic operations below are written in terms of
// `Expected_InvokeWithValue` and `if constexpr` so that they also work when
// `t_EXPECTED_TYPE` is `void`, in which case the callable passed to `and_then`
// (and to `transform`) is invoked with no argument at all.

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              t_ERROR_TYPE&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::and_then(t_FUNCTION&& func) &
{
    typedef typename std::remove_cv<
        typename std::remove_reference<typename Expected_InvokeWithValue<
            t_FUNCTION,
            typename Expected_ValueRef<t_EXPECTED_TYPE>::Lvalue>::type>::
            type>::type ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "and_then: the callable must return a bsl::expected");
    static_assert(
            std::is_same<typename ResultType::error_type, t_ERROR_TYPE>::value,
            "and_then: error_type must be the same");

    if (!this->has_value()) {
        return ResultType(bsl::unexpect, this->error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return std::invoke(std::forward<t_FUNCTION>(func));           // RETURN
    }
    else {
        return std::invoke(std::forward<t_FUNCTION>(func), **this);
                                                                      // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              t_ERROR_TYPE&&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::and_then(t_FUNCTION&& func) &&
{
    typedef typename std::remove_cv<
        typename std::remove_reference<typename Expected_InvokeWithValue<
            t_FUNCTION,
            typename Expected_ValueRef<t_EXPECTED_TYPE>::Rvalue>::type>::
            type>::type ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "and_then: the callable must return a bsl::expected");
    static_assert(
            std::is_same<typename ResultType::error_type, t_ERROR_TYPE>::value,
            "and_then: error_type must be the same");

    if (!this->has_value()) {
        return ResultType(bsl::unexpect, std::move(*this).error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return std::invoke(std::forward<t_FUNCTION>(func));           // RETURN
    }
    else {
        return std::invoke(std::forward<t_FUNCTION>(func), std::move(**this));
                                                                      // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              const t_ERROR_TYPE&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::and_then(
                                                      t_FUNCTION&& func) const&
{
    typedef typename std::remove_cv<
        typename std::remove_reference<typename Expected_InvokeWithValue<
            t_FUNCTION,
            typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstLvalue>::type>::
            type>::type ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "and_then: the callable must return a bsl::expected");
    static_assert(
            std::is_same<typename ResultType::error_type, t_ERROR_TYPE>::value,
            "and_then: error_type must be the same");

    if (!this->has_value()) {
        return ResultType(bsl::unexpect, this->error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return std::invoke(std::forward<t_FUNCTION>(func));           // RETURN
    }
    else {
        return std::invoke(std::forward<t_FUNCTION>(func), **this);
                                                                      // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              const t_ERROR_TYPE&&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::and_then(
                                                     t_FUNCTION&& func) const&&
{
    typedef typename std::remove_cv<
        typename std::remove_reference<typename Expected_InvokeWithValue<
            t_FUNCTION,
            typename Expected_ValueRef<t_EXPECTED_TYPE>::ConstRvalue>::type>::
            type>::type ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "and_then: the callable must return a bsl::expected");
    static_assert(
            std::is_same<typename ResultType::error_type, t_ERROR_TYPE>::value,
            "and_then: error_type must be the same");

    if (!this->has_value()) {
        return ResultType(bsl::unexpect, std::move(*this).error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return std::invoke(std::forward<t_FUNCTION>(func));           // RETURN
    }
    else {
        return std::invoke(std::forward<t_FUNCTION>(func), std::move(**this));
                                                                      // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::Lvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::or_else(t_FUNCTION&& func) &
{
    typedef typename std::remove_cv<typename std::remove_reference<
        std::invoke_result_t<t_FUNCTION, t_ERROR_TYPE&> >::type>::type
        ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "or_else: the callable must return a bsl::expected");
    static_assert(
         std::is_same<typename ResultType::value_type, t_EXPECTED_TYPE>::value,
         "or_else: value_type must be the same");

    if (!this->has_value()) {
        return std::invoke(std::forward<t_FUNCTION>(func), this->error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return ResultType();                                          // RETURN
    }
    else {
        return ResultType(bsl::in_place_t{}, **this);                 // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::Rvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::or_else(t_FUNCTION&& func) &&
{
    typedef typename std::remove_cv<typename std::remove_reference<
        std::invoke_result_t<t_FUNCTION, t_ERROR_TYPE&&> >::type>::type
        ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "or_else: the callable must return a bsl::expected");
    static_assert(
         std::is_same<typename ResultType::value_type, t_EXPECTED_TYPE>::value,
         "or_else: value_type must be the same");

    if (!this->has_value()) {
        return std::invoke(std::forward<t_FUNCTION>(func),
                           std::move(*this).error());                 // RETURN
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return ResultType();                                          // RETURN
    }
    else {
        return ResultType(bsl::in_place_t{}, std::move(**this));
                                                                      // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::ConstLvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::or_else(t_FUNCTION&& func) const&
{
    typedef typename std::remove_cv<typename std::remove_reference<
        std::invoke_result_t<t_FUNCTION, const t_ERROR_TYPE&> >::type>::type
        ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "or_else: the callable must return a bsl::expected");
    static_assert(
         std::is_same<typename ResultType::value_type, t_EXPECTED_TYPE>::value,
         "or_else: value_type must be the same");

    if (!this->has_value()) {
        return std::invoke(std::forward<t_FUNCTION>(func), this->error());
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return ResultType();                                          // RETURN
    }
    else {
        return ResultType(bsl::in_place_t{}, **this);                 // RETURN
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::ConstRvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::or_else(
                                                     t_FUNCTION&& func) const&&
{
    typedef typename std::remove_cv<typename std::remove_reference<
        std::invoke_result_t<t_FUNCTION, const t_ERROR_TYPE&&> >::type>::type
        ResultType;

    static_assert(Expected_IsBslExpected_v<ResultType>,
                  "or_else: the callable must return a bsl::expected");
    static_assert(
         std::is_same<typename ResultType::value_type, t_EXPECTED_TYPE>::value,
         "or_else: value_type must be the same");

    if (!this->has_value()) {
        return std::invoke(std::forward<t_FUNCTION>(func),
                           std::move(*this).error());                 // RETURN
                                                                      // RETURN
    }

    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        return ResultType();                                          // RETURN
    }
    else {
        return ResultType(bsl::in_place_t{}, std::move(**this));
                                                                      // RETURN
    }
}

// `transform` and `transform_error` helpers

namespace bsl {

/// Return a `t_EXPECTED` holding, as the alternative that the specified `tag`
/// selects, the result of invoking the specified `function` on the specified
/// `args`.  When `t_EXPECTED` stores its alternatives in a union -- neither
/// type is allocator-aware -- the alternative is initialized directly from
/// the invocation, as the standard requires: nothing is moved, and the result
/// need not be movable.  The `bsl::variant` and `bsl::optional` storage of an
/// allocator-aware `t_EXPECTED` cannot initialize an alternative from an
/// invocation, so the result is moved into place, and must be movable.
template <class t_EXPECTED, class t_TAG, class t_FUNCTION, class... t_ARGS>
constexpr t_EXPECTED Expected_InvokeInto(t_TAG        tag,
                                         t_FUNCTION&& function,
                                         t_ARGS&&...  args)
{
    typedef typename t_EXPECTED::value_type Value;
    typedef typename t_EXPECTED::error_type Error;

    if constexpr (!BloombergLP::bslma::UsesBslmaAllocator<Value>::value &&
                  !BloombergLP::bslma::UsesBslmaAllocator<Error>::value) {
        typedef Expected_InvokeTag<
                    std::is_same<t_TAG, bsl::in_place_t>::value ? 0 : 1>
                                                                     InvokeTag;

        return t_EXPECTED(InvokeTag(),
                          std::forward<t_FUNCTION>(function),
                          std::forward<t_ARGS>(args)...);
    }
    else {
        return t_EXPECTED(tag,
                          std::invoke(std::forward<t_FUNCTION>(function),
                                      std::forward<t_ARGS>(args)...));
    }
}

}  // close namespace bsl

// `transform` implementations

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              t_ERROR_TYPE&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform(t_FUNCTION&& func) &
{
    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        using ResultType =
              typename std::remove_cv<std::invoke_result_t<t_FUNCTION> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(bsl::unexpect,
                                                           this->error());
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func));
        }
    }
    else {
        using ResultType = typename std::remove_cv<
            std::invoke_result_t<t_FUNCTION, t_EXPECTED_TYPE&> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(bsl::unexpect,
                                                           this->error());
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func), **this);
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func),
                       **this);
        }
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              t_ERROR_TYPE&&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform(t_FUNCTION&& func) &&
{
    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        using ResultType =
              typename std::remove_cv<std::invoke_result_t<t_FUNCTION> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(
                                                     bsl::unexpect,
                                                     std::move(this->error()));
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func));
        }
    }
    else {
        using ResultType = typename std::remove_cv<
            std::invoke_result_t<t_FUNCTION, t_EXPECTED_TYPE&&> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(
                                                     bsl::unexpect,
                                                     std::move(this->error()));
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func),
                        std::move(**this));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func),
                       std::move(**this));
        }
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              const t_ERROR_TYPE&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform(
                                                      t_FUNCTION&& func) const&
{
    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        using ResultType =
              typename std::remove_cv<std::invoke_result_t<t_FUNCTION> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(bsl::unexpect,
                                                           this->error());
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func));
        }
    }
    else {
        using ResultType = typename std::remove_cv<
            std::invoke_result_t<t_FUNCTION, const t_EXPECTED_TYPE&> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(bsl::unexpect,
                                                           this->error());
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func), **this);
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func),
                       **this);
        }
    }
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              const t_ERROR_TYPE&&,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform(
                                                     t_FUNCTION&& func) const&&
{
    if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
        using ResultType =
              typename std::remove_cv<std::invoke_result_t<t_FUNCTION> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(
                                                     bsl::unexpect,
                                                     std::move(this->error()));
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func));
        }
    }
    else {
        using ResultType = typename std::remove_cv<
            std::invoke_result_t<t_FUNCTION, const t_EXPECTED_TYPE&&> >::type;
        if (!this->has_value()) {
            return bsl::expected<ResultType, t_ERROR_TYPE>(
                                                     bsl::unexpect,
                                                     std::move(this->error()));
        }
        if constexpr (std::is_void<ResultType>::value) {
            std::invoke(std::forward<t_FUNCTION>(func),
                        std::move(**this));
            return bsl::expected<ResultType, t_ERROR_TYPE>();
        }
        else {
            return Expected_InvokeInto<
                           bsl::expected<ResultType, t_ERROR_TYPE> >(
                       bsl::in_place_t{},
                       std::forward<t_FUNCTION>(func),
                       std::move(**this));
        }
    }
}

// `transform_error` implementations

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::Lvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform_error(
                                                           t_FUNCTION&& func) &
{
    using ResultType = typename std::remove_cv<
        std::invoke_result_t<t_FUNCTION, t_ERROR_TYPE&> >::type;
    if (this->has_value()) {
        if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>();
        }
        else {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>(
                                                             bsl::in_place_t{},
                                                             **this);
        }
    }
    return Expected_InvokeInto<bsl::expected<t_EXPECTED_TYPE, ResultType> >(
                       bsl::unexpect,
                       std::forward<t_FUNCTION>(func),
                       this->error());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::Rvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform_error(
                                                          t_FUNCTION&& func) &&
{
    using ResultType = typename std::remove_cv<
        std::invoke_result_t<t_FUNCTION, t_ERROR_TYPE&&> >::type;
    if (this->has_value()) {
        if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>();
        }
        else {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>(
                                                     bsl::in_place_t{},
                                                     std::move(**this));
        }
    }
    return Expected_InvokeInto<bsl::expected<t_EXPECTED_TYPE, ResultType> >(
                       bsl::unexpect,
                       std::forward<t_FUNCTION>(func),
                       std::move(this->error()));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::ConstLvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform_error(
                                                      t_FUNCTION&& func) const&
{
    using ResultType = typename std::remove_cv<
        std::invoke_result_t<t_FUNCTION, const t_ERROR_TYPE&> >::type;
    if (this->has_value()) {
        if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>();
        }
        else {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>(
                                                             bsl::in_place_t{},
                                                             **this);
        }
    }
    return Expected_InvokeInto<bsl::expected<t_EXPECTED_TYPE, ResultType> >(
                       bsl::unexpect,
                       std::forward<t_FUNCTION>(func),
                       this->error());
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
template <class t_FUNCTION,
          typename bsl::Expected_Propagates<
              typename bsl::Expected_ValueRef<t_EXPECTED_TYPE>::ConstRvalue,
              t_FUNCTION>::type>
BSLS_KEYWORD_CONSTEXPR_CPP14 auto
bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::transform_error(
                                                     t_FUNCTION&& func) const&&
{
    using ResultType = typename std::remove_cv<
        std::invoke_result_t<t_FUNCTION, const t_ERROR_TYPE&&> >::type;
    if (this->has_value()) {
        if constexpr (bsl::is_void<t_EXPECTED_TYPE>::value) {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>();
        }
        else {
            return bsl::expected<t_EXPECTED_TYPE, ResultType>(
                                                     bsl::in_place_t{},
                                                     std::move(**this));
        }
    }
    return Expected_InvokeInto<bsl::expected<t_EXPECTED_TYPE, ResultType> >(
                       bsl::unexpect,
                       std::forward<t_FUNCTION>(func),
                       std::move(this->error()));
}

#else  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

// Before C++17 the monadic operations return this `expected` instantiation
// rather than deducing a type; see the note on `Expected_AndThenImp` above.
// `BSLSTL_EXPECTED_MONADIC_DEF` writes out the body once for each of the
// ref-qualified overloads, or for the `const`/non-`const` pair where the
// language has no ref-qualifiers.  `HELPER` names the free function that does
// the work; the `&&`- and `const&&`-qualified overloads move `*this` into it
// first, so `HELPER` sees the rvalue-ness and moves in turn.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#define BSLSTL_EXPECTED_MONADIC_DEF(NAME, HELPER)                             \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)& \
    {                                                                         \
        return bsl::HELPER(*this,                                             \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }                                                                         \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                        BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func)&& \
    {                                                                         \
        return bsl::HELPER(BloombergLP::bslmf::MovableRefUtil::move(*this),   \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }                                                                         \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                   BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const& \
    {                                                                         \
        return bsl::HELPER(*this,                                             \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }                                                                         \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                  BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const&& \
    {                                                                         \
        return bsl::HELPER(BloombergLP::bslmf::MovableRefUtil::move(*this),   \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }
#else
#define BSLSTL_EXPECTED_MONADIC_DEF(NAME, HELPER)                             \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                          BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) \
    {                                                                         \
        return bsl::HELPER(*this,                                             \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }                                                                         \
    template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>                      \
    template <class t_FUNCTION>                                               \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>                              \
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::NAME(                       \
                    BSLS_COMPILERFEATURES_FORWARD_REF(t_FUNCTION) func) const \
    {                                                                         \
        return bsl::HELPER(*this,                                             \
                           BSLS_COMPILERFEATURES_FORWARD(t_FUNCTION, func));  \
    }
#endif

BSLSTL_EXPECTED_MONADIC_DEF(and_then, Expected_AndThen)
BSLSTL_EXPECTED_MONADIC_DEF(or_else, Expected_OrElse)
BSLSTL_EXPECTED_MONADIC_DEF(transform, Expected_Transform)
BSLSTL_EXPECTED_MONADIC_DEF(transform_error, Expected_TransformError)

#undef BSLSTL_EXPECTED_MONADIC_DEF
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY else

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE,
              typename bsl::Expected_DecayedError<t_ERROR_TYPE>::type>
bsl::make_unexpected_error(
                         BSLS_COMPILERFEATURES_FORWARD_REF(t_ERROR_TYPE) error)
{
    typedef typename bsl::Expected_DecayedError<t_ERROR_TYPE>::type ErrorType;

    return bsl::expected<t_EXPECTED_TYPE, ErrorType>(
                     bsl::unexpect,
                     BSLS_COMPILERFEATURES_FORWARD(t_ERROR_TYPE, error));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
bsl::expected<t_EXPECTED_TYPE,
              typename bsl::Expected_DecayedError<t_ERROR_TYPE>::type>
bsl::make_unexpected_error(
     bsl::allocator_arg_t,
     typename bsl::expected<
         t_EXPECTED_TYPE,
         typename bsl::Expected_DecayedError<t_ERROR_TYPE>::type>::AllocType
                                                     allocator,
     BSLS_COMPILERFEATURES_FORWARD_REF(t_ERROR_TYPE) error)
{
    typedef typename bsl::Expected_DecayedError<t_ERROR_TYPE>::type ErrorType;

    return bsl::expected<t_EXPECTED_TYPE, ErrorType>(
                     bsl::allocator_arg,
                     allocator,
                     bsl::unexpect,
                     BSLS_COMPILERFEATURES_FORWARD(t_ERROR_TYPE, error));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, class t_ARG>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::enable_if<
    !bsl::is_same<t_ARG, t_ERROR_TYPE>::value,
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE> >::type
bsl::make_unexpected_error(BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG) arg)
{
    return bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>(
                                   bsl::unexpect,
                                   BSLS_COMPILERFEATURES_FORWARD(t_ARG, arg));
}

template <class t_EXPECTED_TYPE, class t_ERROR_TYPE, class t_ARG>
inline
BSLS_KEYWORD_CONSTEXPR_CPP14
typename bsl::enable_if<
    !bsl::is_same<t_ARG, t_ERROR_TYPE>::value,
    bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE> >::type
bsl::make_unexpected_error(
  bsl::allocator_arg_t,
  typename bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>::AllocType allocator,
  BSLS_COMPILERFEATURES_FORWARD_REF(t_ARG)                         arg)
{
    return bsl::expected<t_EXPECTED_TYPE, t_ERROR_TYPE>(
                                   bsl::allocator_arg,
                                   allocator,
                                   bsl::unexpect,
                                   BSLS_COMPILERFEATURES_FORWARD(t_ARG, arg));
}

#undef BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS
#undef BSLSTL_EXPECTED_HAS_UNION_STORAGE
#undef BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE
#undef BSLSTL_EXPECTED_ACCESS
#undef BSLSTL_EXPECTED_DEFAULT_TEMPLATE_ARG
#undef BSLSTL_EXPECTED_IS_ASSIGNABLE
#undef BSLSTL_EXPECTED_IS_CONVERTIBLE
#undef BSLSTL_EXPECTED_IS_COPY_ASSIGNABLE
#undef BSLSTL_EXPECTED_IS_COPY_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_DEFAULT_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_MOVE_ASSIGNABLE
#undef BSLSTL_EXPECTED_IS_MOVE_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_NOTHROW_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_NOTHROW_MOVE_ASSIGNABLE
#undef BSLSTL_EXPECTED_IS_NOTHROW_MOVE_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_NOTHROW_SWAPPABLE
#undef BSLSTL_EXPECTED_IS_SAME
#undef BSLSTL_EXPECTED_IS_SWAPPABLE
#undef BSLSTL_EXPECTED_IS_TRIVIALLY_COPY_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_TRIVIALLY_DESTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_TRIVIALLY_MOVE_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_IS_VOID
#undef BSLSTL_EXPECTED_IS_CONSTRUCTIBLE
#undef BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONSTRUCT
#undef BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONSTRUCT
#undef BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONSTRUCT
#undef BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONSTRUCT
#undef BSLSTL_EXPECTED_DEFINE_IF_NO_IMPLICIT_CONVERT_EXPECTED
#undef BSLSTL_EXPECTED_DECLARE_IF_NO_IMPLICIT_CONVERT_EXPECTED
#undef BSLSTL_EXPECTED_DEFINE_IF_IMPLICIT_CONVERT_EXPECTED
#undef BSLSTL_EXPECTED_DECLARE_IF_IMPLICIT_CONVERT_EXPECTED
#undef BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS_FROM_VALUE
#undef BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS_FROM_VALUE
#undef BSLSTL_EXPECTED_DEFINE_IF_CONSTRUCTS
#undef BSLSTL_EXPECTED_DECLARE_IF_CONSTRUCTS

#endif // End C++11 code

#endif  // INCLUDED_BSLSTL_EXPECTED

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
