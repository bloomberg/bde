// bslstl_badexpectedaccess.h                                         -*-C++-*-

#ifndef INCLUDED_BSLSTL_BADEXPECTEDACCESS
#define INCLUDED_BSLSTL_BADEXPECTEDACCESS

#include <bsls_ident.h>
BSLS_IDENT("$Id: $")

//@PURPOSE: Provide an exception thrown on invalid `bsl::expected` access.
//
//@CLASSES:
//  bsl::bad_expected_access: exception thrown when accessing unexpected value
//
//@CANONICAL_HEADER: bsl_expected.h
//
//@SEE_ALSO: bslstl_expected, bslstl_unexpected
//
//@DESCRIPTION: This component provides `bsl::bad_expected_access`, the
// standard exception thrown when the value of a `bsl::expected` object is
// accessed while that object holds an error.  Its single template parameter,
// `t_ERROR_TYPE`, is the type of the error the exception carries, and its
// `error` accessor returns that error.  The empty specialization
// `bsl::bad_expected_access<void>` is the base class of every other
// specialization and provides only `what`, so client code can catch an invalid
// access without naming the error type.
//
// An allocator-aware `t_ERROR_TYPE` is constructed with the *global*
// allocator.  The exception travels out of the scope that threw it, and would
// otherwise outlive the allocator that supplied its error.  A copy uses the
// global allocator current at the time; a move keeps the original's
// allocator, so that it does not allocate.
//
///Differences from (C++26) Standard
///---------------------------------
// | Feature         | Standard                 | BDE Implementation          |
// | :-------------- | :----------------------- | :-------------------------- |
// | constexpr       | All methods constexpr    | Never constexpr (1)         |
// | Allocator usage | No PMR allocator use     | The *global* allocator (2)  |
// | Copy/move ctors | Defaulted; cond. trivial | Never trivial (1, 4)        |
// | Copy/move op=   | Defaulted; cond. deleted | Never available (3)         |
// | Value ctor      | Takes `E` by value       | `const E&` and `E&&` (5)    |
// | Language level  | C++23                    | Every mode, from C++03 (4)  |
//
// 1. The contained error is held in a `bslalg::ConstructorProxy`, which is
//    neither a literal type nor assignable.
// 2. An allocator-aware error reaches the exception through the global
//    allocator, because the exception outlives the scope that threw it.
// 3. `bsl::is_copy_assignable<bsl::bad_expected_access<E> >` is `false` for
//    every `E`, where the standard's is `true` whenever `E` is copy
//    assignable.  Nothing needs to assign to a live exception object, so
//    this costs nothing in practice, but a trait that asks may get a
//    different answer here.
// 4. See {Language Level} below.
// 5. Taken by value, an allocator-aware error would be copied twice: into
//    the parameter, with the default allocator, then into the exception,
//    with the global allocator.  The two overloads copy or move it once and
//    leave the default allocator alone.  They accept every argument the
//    standard's constructor accepts.
//
///Language Level
///--------------
// This component works in every language mode BDE supports, down to C++03.
//
// Below C++20:
//
// * The copy constructor is declared for every error type, so
//   `std::is_copy_constructible` answers `true` even for a move-only error,
//   and a copy fails to compile only when attempted.  C++20 states the
//   condition with a `requires` clause.
//
// Below C++11:
//
// * Two of the four `error` overloads are missing.  Ref-qualifiers arrived in
//   C++11, so the rvalue-qualified pair cannot be declared, and `error()` on
//   an rvalue returns an lvalue reference.  `bsl::optional::value` makes the
//   same tradeoff.
//
// Neither restriction changes the meaning of code that observes it, so code
// written for an older mode keeps working when compiled in a newer one.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Reporting an invalid access
///- - - - - - - - - - - - - - - - - - -
// Suppose we are writing a small type that holds either an `int` result or an
// `int` error code, and the accessor that returns the result must report the
// error when there is no result.  `bsl::expected` does exactly this, and --
// like `bsl::expected` -- we report it by throwing a
// `bsl::bad_expected_access` carrying the error.  First, we define the type:
// ```
// class IntResult {
//
//     // DATA
//     int  d_data;      // the result, or the error code
//     bool d_hasValue;  // `true` if `d_data` is the result
//
//   public:
//     // CLASS METHODS
//
//     /// Return an `IntResult` holding the specified `error` code.
//     static IntResult makeError(int error)
//     {
//         IntResult result(error);
//         result.d_hasValue = false;
//         return result;
//     }
//
//     // CREATORS
//
//     /// Create an `IntResult` holding the specified `value`.
//     IntResult(int value)                                       // IMPLICIT
//     : d_data(value)
//     , d_hasValue(true)
//     {
//     }
//
//     // ACCESSORS
//
//     /// Return the held result.  Throw a `bsl::bad_expected_access<int>`
//     /// carrying the held error code if this object holds an error.
//     int value() const
//     {
//         if (!d_hasValue) {
//             BSLS_THROW(bsl::bad_expected_access<int>(d_data));
//         }
//         return d_data;
//     }
// };
// ```
// Then, we call `value` on an object that holds an error, and catch the
// resulting exception.  Its `error` accessor reports the error that was held:
// ```
// void example1()
// {
//     const int k_BAD_INPUT = -7;
//
//     IntResult good(42);
//     assert(42 == good.value());
//
//     IntResult bad = IntResult::makeError(k_BAD_INPUT);
//
//     try {
//         int value = bad.value();  // throws
//         assert(0 == value);       // not reached
//     }
//     catch (const bsl::bad_expected_access<int>& e) {
//         assert(k_BAD_INPUT == e.error());
//     }
// ```
// Finally, code that does not care about the error type catches the `void`
// specialization, the base class of every other specialization, and reports
// the generic message `what` returns:
// ```
//     try {
//         int value = bad.value();  // throws
//         assert(0 == value);       // not reached
//     }
//     catch (const bsl::bad_expected_access<void>& e) {
//         assert(0 == strcmp("Bad expected access", e.what()));
//     }
// }
// ```

#include <bslscm_version.h>

#include <bslstl_exception.h>

#include <bsla_nodiscard.h>

#include <bslalg_constructorproxy.h>

#include <bslma_allocator.h>
#include <bslma_default.h>

#include <bslmf_isnothrowmoveconstructible.h>
#include <bslmf_movableref.h>

#include <bsls_compilerfeatures.h>
#include <bsls_exceptionutil.h>
#include <bsls_keyword.h>
#include <bsls_libraryfeatures.h>

#include <exception>

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#include <utility>  // `std::move`
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
#include <type_traits>  // `std::is_copy_constructible`
#endif

namespace bsl {

                         // =========================
                         // class bad_expected_access
                         // =========================

template <class t_ERROR_TYPE>
class bad_expected_access;

/// This empty specialization is the base class of the primary template.  Its
/// `what` accessor returns a generic error message.
template <>
class bad_expected_access<void> : public std::exception {
  protected:
    // CREATORS

    /// Create a `bad_expected_access<void>` object.  Note that these members
    /// are written out rather than defaulted: `= default` is not available in
    /// C++03, and the bodies are what the compiler would generate.
    bad_expected_access() BSLS_KEYWORD_NOEXCEPT {}
    bad_expected_access(const bad_expected_access& original)
                                                         BSLS_KEYWORD_NOEXCEPT
    : std::exception(original)
    {
    }

    /// Destroy this object.
    ~bad_expected_access() BSLS_EXCEPTION_VIRTUAL_NOTHROW
                                                  BSLS_KEYWORD_OVERRIDE {}

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs`, and return a
    /// reference providing modifiable access to this object.
    bad_expected_access& operator=(const bad_expected_access& rhs)
                                                         BSLS_KEYWORD_NOEXCEPT
    {
        std::exception::operator=(rhs);
        return *this;
    }

  public:
    // ACCESSORS

    /// Return a pointer to the string literal "Bad expected access", which
    /// lives for the duration of the program.  The caller must not free it.
    /// Note that this deliberately avoids the `bsls_exceptionutil` macro
    /// `BSLS_NOTHROW_SPEC`: several standard libraries declare `what` in the
    /// base `exception` class with an explicit no-throw specification even in
    /// a build that does not recognize exceptions.
    const char *what() const BSLS_EXCEPTION_VIRTUAL_NOTHROW
                                                  BSLS_KEYWORD_OVERRIDE;
};

/// This class template is the STL-compliant exception thrown when the value of
/// a `bsl::expected` object is accessed while that object holds an error.  The
/// single template parameter, `t_ERROR_TYPE`, is the type of that error, and
/// the `error` accessor returns it.  `t_ERROR_TYPE` must be copyable.  The
/// class derives from the payload-free `bad_expected_access<void>`, which in
/// turn derives from `std::exception`.  An allocator-aware `t_ERROR_TYPE` is
/// constructed with the global allocator: the exception may outlive the
/// allocator of the `bsl::expected` that threw it.  A move keeps the
/// allocator of the original.
template <class t_ERROR_TYPE>
class bad_expected_access : public bad_expected_access<void> {
  private:
    BloombergLP::bslma::Allocator *d_allocator_p;  // allocator of the error

    BloombergLP::bslalg::ConstructorProxy<t_ERROR_TYPE>
        d_errorProxy;  // wrapper around the error value

  public:
    // CREATORS

    /// Create a `bad_expected_access` object holding a copy of the specified
    /// `error`.  In C++20 and later this constructor participates in
    /// overload resolution only if `t_ERROR_TYPE` is copy constructible.
    /// Note that the standard takes `error` by value; see {Differences from
    /// (C++26) Standard}.
    explicit bad_expected_access(const t_ERROR_TYPE& error)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Create a `bad_expected_access` object holding the specified `error`,
    /// moved into this object.  `error` is left in a valid but unspecified
    /// state.  Note that the standard takes `error` by value; see
    /// {Differences from (C++26) Standard}.
    explicit bad_expected_access(
                          BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error);

    /// Create a `bad_expected_access` object holding a copy of the error held
    /// by the specified `original` object.  In C++20 and later this
    /// constructor participates in overload resolution only if `t_ERROR_TYPE`
    /// is copy constructible; see {Language Level}.
    bad_expected_access(const bad_expected_access& original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
        ;

    /// Create a `bad_expected_access` object holding the error moved out of
    /// the specified `original`, which is left in a valid but unspecified
    /// state.  The moved error keeps the allocator of the original, even if
    /// the global allocator has changed since, so the move does not allocate
    /// and is `noexcept` when `t_ERROR_TYPE`'s move is.
    bad_expected_access(
              BloombergLP::bslmf::MovableRef<bad_expected_access> original)
        BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
            bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value);

    /// Destroy this object.
    ~bad_expected_access() BSLS_EXCEPTION_VIRTUAL_NOTHROW
                                                  BSLS_KEYWORD_OVERRIDE;

    // ACCESSORS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this exception object.
    BSLA_NODISCARD const t_ERROR_TYPE&  error() const& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&        error() & BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD const t_ERROR_TYPE&& error() const&& BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&&       error() && BSLS_KEYWORD_NOEXCEPT;
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    /// Return the error value contained in this exception object.  Note that
    /// the standard's two rvalue-qualified overloads need ref-qualifiers, so
    /// in this language mode `error()` on an rvalue returns an lvalue
    /// reference, exactly as `bsl::optional::value` does.
    BSLA_NODISCARD const t_ERROR_TYPE&  error() const BSLS_KEYWORD_NOEXCEPT;
    BSLA_NODISCARD t_ERROR_TYPE&        error() BSLS_KEYWORD_NOEXCEPT;
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

    /// Return a pointer to the string literal "Bad expected access", which
    /// lives for the duration of the program.  The caller must not free it.
    const char *what() const BSLS_EXCEPTION_VIRTUAL_NOTHROW
                                                  BSLS_KEYWORD_OVERRIDE;
};

// ============================================================================
//                           INLINE DEFINITIONS
// ============================================================================

                      // -------------------------------
                      // class bad_expected_access<void>
                      // -------------------------------

inline
const char *bsl::bad_expected_access<void>::what() const
                                        BSLS_EXCEPTION_VIRTUAL_NOTHROW
{
    return "Bad expected access";
}
                         // -------------------------
                         // class bad_expected_access
                         // -------------------------

// CREATORS

template <class t_ERROR_TYPE>
inline
bsl::bad_expected_access<t_ERROR_TYPE>::bad_expected_access(
                                                    const t_ERROR_TYPE& error)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
: d_allocator_p(BloombergLP::bslma::Default::globalAllocator())
, d_errorProxy(error, d_allocator_p)
{
}

template <class t_ERROR_TYPE>
inline
bsl::bad_expected_access<t_ERROR_TYPE>::bad_expected_access(
                           BloombergLP::bslmf::MovableRef<t_ERROR_TYPE> error)
: d_allocator_p(BloombergLP::bslma::Default::globalAllocator())
, d_errorProxy(BloombergLP::bslmf::MovableRefUtil::move(error), d_allocator_p)
{
}

template <class t_ERROR_TYPE>
inline
bsl::bad_expected_access<t_ERROR_TYPE>::bad_expected_access(
                                           const bad_expected_access& original)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    requires(std::is_copy_constructible<t_ERROR_TYPE>::value)
#endif
: bad_expected_access<void>(original)
, d_allocator_p(BloombergLP::bslma::Default::globalAllocator())
, d_errorProxy(original.d_errorProxy, d_allocator_p)
{
}

template <class t_ERROR_TYPE>
inline
bsl::bad_expected_access<t_ERROR_TYPE>::bad_expected_access(
               BloombergLP::bslmf::MovableRef<bad_expected_access> original)
                   BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(
                       bsl::is_nothrow_move_constructible<t_ERROR_TYPE>::value)
: bad_expected_access<void>(
                      BloombergLP::bslmf::MovableRefUtil::access(original))
, d_allocator_p(
            BloombergLP::bslmf::MovableRefUtil::access(original).d_allocator_p)
, d_errorProxy(BloombergLP::bslmf::MovableRefUtil::move(
                   BloombergLP::bslmf::MovableRefUtil::access(original)
                                                              .d_errorProxy),
               d_allocator_p)
{
}

// Note that the destructor's name is not qualified with `bsl::`: ISO C++
// looks up the name after `::~` in the scope of the name before it, and
// `-pedantic` rejects the qualified form.
template <class t_ERROR_TYPE>
inline
bad_expected_access<t_ERROR_TYPE>::~bad_expected_access()
                                        BSLS_EXCEPTION_VIRTUAL_NOTHROW
{
}

// ACCESSORS
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE>
inline
const t_ERROR_TYPE&
bsl::bad_expected_access<t_ERROR_TYPE>::error() const& BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE>
inline
t_ERROR_TYPE& bsl::bad_expected_access<t_ERROR_TYPE>::error(
                                                      ) & BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE>
inline
const t_ERROR_TYPE&&
bsl::bad_expected_access<t_ERROR_TYPE>::error() const&& BSLS_KEYWORD_NOEXCEPT
{
    return std::move(d_errorProxy.object());
}

template <class t_ERROR_TYPE>
inline
t_ERROR_TYPE&& bsl::bad_expected_access<t_ERROR_TYPE>::error(
                                                     ) && BSLS_KEYWORD_NOEXCEPT
{
    return std::move(d_errorProxy.object());
}
#else   // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
template <class t_ERROR_TYPE>
inline
const t_ERROR_TYPE&
bsl::bad_expected_access<t_ERROR_TYPE>::error() const BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}

template <class t_ERROR_TYPE>
inline
t_ERROR_TYPE&
bsl::bad_expected_access<t_ERROR_TYPE>::error() BSLS_KEYWORD_NOEXCEPT
{
    return d_errorProxy.object();
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS else

template <class t_ERROR_TYPE>
inline
const char *bsl::bad_expected_access<t_ERROR_TYPE>::what() const
                                        BSLS_EXCEPTION_VIRTUAL_NOTHROW
{
    return "Bad expected access";
}

}  // close namespace bsl

#endif  // INCLUDED_BSLSTL_BADEXPECTEDACCESS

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
