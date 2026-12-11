// bslstl_expected.xt.cpp                                             -*-C++-*-

#include <bsls_platform.h>

// The following suppresses gcc false positives in inlined functions from the
// included headers.  At `-O2`, gcc reports reads of values that case 22 has
// just constructed in place -- via `bsl::optional`, `bsl::variant`, and
// placement `new` -- as "maybe uninitialized", and reports the `bsl::variant`
// index as "partly outside array bounds" of an object whose type it confuses
// with another instantiation's.  The set of warnings changes with the gcc
// version and target, and every flagged value is checked at run time.
#ifdef BSLS_PLATFORM_PRAGMA_GCC_DIAGNOSTIC_GCC
#pragma GCC diagnostic ignored "-Warray-bounds"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif

#include <bslstl_expected.h>

#include <bsla_maybeunused.h>

#include <bslma_allocator.h>
#include <bslma_allocatorutil.h>
#include <bslma_default.h>
#include <bslma_defaultallocatorguard.h>
#include <bslma_destructionutil.h>
#include <bslma_destructorguard.h>
#include <bslma_testallocator.h>
#include <bslma_testallocatorexception.h>
#include <bslma_testallocatormonitor.h>
#include <bslma_usesbslmaallocator.h>

#include <bslmf_assert.h>
#include <bslmf_integralconstant.h>
#include <bslmf_isnothrowmoveconstructible.h>
#include <bslmf_issame.h>
#include <bslmf_isvoid.h>
#include <bslmf_movableref.h>
#include <bslmf_nestedtraitdeclaration.h>
#include <bslmf_usesallocatorargt.h>

#include <bsls_assert.h>
#include <bsls_asserttest.h>
#include <bsls_compilerfeatures.h>
#include <bsls_exceptionutil.h>
#include <bsls_bsltestutil.h>
#include <bsls_libraryfeatures.h>
#include <bsls_nameof.h>
#include <bsls_objectbuffer.h>
#include <bsls_review.h>

// `bslstl_ostream.h` once put the C++98 function `std::unexpected` into
// namespace `bsl`, which clashed with the class template before C++17.
#include <bslstl_ostream.h>  // for testing only
#include <bslstl_pair.h>    // for testing only
#include <bslstl_string.h>  // for testing only
#include <bslstl_vector.h>  // for testing only

#include <bsltf_allocargumenttype.h>
#include <bsltf_allocemplacabletesttype.h>
#include <bsltf_argumenttype.h>
#include <bsltf_convertiblevaluewrapper.h>
#include <bsltf_alloctesttype.h>
#include <bsltf_copymovetracker.h>
#include <bsltf_emplacabletesttype.h>
#include <bsltf_movablealloctesttype.h>
#include <bsltf_movabletesttype.h>
#include <bsltf_moveonlyalloctesttype.h>
#include <bsltf_movestate.h>
#include <bsltf_noncopyconstructibletesttype.h>
#include <bsltf_nonoptionalalloctesttype.h>
#include <bsltf_stdalloctesttype.h>
#include <bsltf_stdtestallocator.h>
#include <bsltf_templatetestfacility.h>
#include <bsltf_wellbehavedmoveonlyalloctesttype.h>

#include <exception>  // `std::exception`
#include <new>        // placement `new`
#include <utility>    // `std::swap`

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
#include <type_traits>
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP20_CONCEPTS
#include <concepts>  // `std::equality_comparable`
#endif

#include <errno.h>   // `errno`, `ERANGE`
#include <limits.h>  // `INT_MIN`, `INT_MAX`
#include <stdio.h>   // `printf`, `fflush`, `fprintf`
#include <stdlib.h>  // `atoi`, `strtol`
#include <string.h>  // `strcmp`

// ============================================================================
//                                 TEST PLAN
// ----------------------------------------------------------------------------
//@bdetdsplit PARTS (syntax version 1.0.0)
//@
//@# This test driver will be split into multiple parts for faster compilation
//@# using bde_xt_cpp_splitter.py from the bde-tools repo.  Each line below
//@# controls which test cases from this file will be included in one (or more)
//@# standalone test drivers.  Specific contents of each part can be further
//@# controlled by //@bdetdsplit comments throughout this file, for which full
//@# documentation can be found by running:
//@#    bde_xt_cpp_splitter --help usage-guide
//@
//@  CASES: 1..21, 24..END
//@  CASES: 22.SLICES
//@  CASES: 23.SLICES
// ----------------------------------------------------------------------------
//                                  Overview
//                                  --------
// The component under test provides `bsl::expected<t_EXPECTED_TYPE,
// t_ERROR_TYPE>`, an allocator-aware implementation of the C++23
// `std::expected`, including the required `t_EXPECTED_TYPE == void`
// specialization.  The other two types of the family, `bsl::unexpected` and
// `bsl::bad_expected_access`, now live in `bslstl_unexpected` and
// `bslstl_badexpectedaccess` and are tested there; they appear here only as
// arguments to, and results of, `bsl::expected` operations.
//
// `bsl::expected` is a value-semantic type whose salient attributes are its
// engaged/unengaged state (`has_value()`) and, depending on that state, either
// the contained value or the contained error.  Its primary manipulators are
// the `unexpect_t` and `in_place_t` constructors, `emplace`, and the
// assignment operators; its basic accessors are `has_value`, `operator*`,
// `value`, `error`, and `get_allocator`.  It provides no `print` method, no
// `operator<<`, and no `bslx` support, so those canonical cases are "not
// applicable" below and say so explicitly rather than being omitted.
//
// The type is allocator-aware if -- and only if -- at least one of
// `t_EXPECTED_TYPE` and `t_ERROR_TYPE` is allocator-aware, in which case every
// constructor has an allocator-extended (`bsl::allocator_arg_t`-leading)
// counterpart.  A large part of this test driver is therefore devoted to
// allocator propagation and to verifying that no operation reaches for the
// default allocator when an allocator has been supplied; case 14 is dedicated
// to that, and a leak check in `main` backstops every other case.
//
// Because the implementation is layered over `bsl::variant` and
// `bsl::optional`, exception safety is not automatic: case 16 verifies that a
// throwing operation leaves the object in its prior state and, in particular,
// that `bsl::expected` never enters a `valueless_by_exception`-like state,
// which `std::expected` does not have.
//
// `bsl::expected` works in every language mode BDE supports, down to C++03,
// and this driver runs in each of them.  Two cases key off the language: case
// 18 needs the `noexcept` operator, and case 20 needs C++20, where alone the
// type is literal.  Individual blocks that exercise an rvalue-qualified
// overload, a braced-init-list, or a type-changing monadic call are guarded
// on the feature they use.
//
// A form that C++03 forces on the caller is checked in *every* mode, not only
// in C++03, because such a form is a restriction and has to keep working when
// the same source is later compiled as C++17 or newer: case 12 runs the
// type-preserving monadic calls everywhere, and the `MovableRef` overloads
// are reached through `MoveUtil::move` throughout.  The exceptions are listed
// in {Pre-C++20 Differences} in the header; the one this driver has to
// split on is how many copies and moves `unexpected`'s allocator-extended
// forwarding constructor makes (case 14), which is a real behavioral
// difference rather than a narrower spelling.
//
// Primary Manipulators:
//  * template <class... A> explicit expected(unexpect_t, A&&...);
//  * template <class... A> T& emplace(A&&...);
//
// Basic Accessors:
//  * bool has_value() const;
//  * const T& operator*() const&;
//  * const E& error() const&;
//
// Global Concerns:
//  * No operation allocates from the default allocator unless it is documented
//    to do so.
//  * No memory is leaked by any operation.
//  * Precondition violations are detected in appropriate build modes.
//  * `noexcept` specifications match the standard (or a documented deviation).
// ----------------------------------------------------------------------------
// CREATORS
// [ 2] expected();
// [14] expected(allocator_arg_t, allocator_type);
// [ 7] expected(const expected&);
// [ 7] expected(expected&&);
// [14] expected(allocator_arg_t, allocator_type, const expected&);
// [14] expected(allocator_arg_t, allocator_type, expected&&);
// [11] template <class U, class G> expected(const expected<U, G>&);
// [11] template <class U, class G> expected(expected<U, G>&&);
// [14] expected(allocator_arg_t, alloc, const expected<U, G>&);
// [14] expected(allocator_arg_t, alloc, expected<U, G>&&);
// [11] expected(allocator_arg_t, alloc, expected<U, G>&&);
// [ 2] template <class U> expected(U&&);
// [14] template <class U> expected(allocator_arg_t, allocator_type, U&&);
// [ 2] template <class G> expected(const unexpected<G>&);
// [ 2] template <class G> expected(unexpected<G>&&);
// [11] template <class G> expected(unexpected<G>&&);
// [14] template <class G> expected(allocator_arg_t, alloc, const unexp<G>&);
// [14] template <class G> expected(allocator_arg_t, alloc, unexpected<G>&&);
// [11] expected(allocator_arg_t, alloc, unexpected<G>&&);
// [ 2] template <class... A> explicit expected(in_place_t, A&&...);
// [ 2] template <class... A> explicit expected(unexpect_t, A&&...);
// [ 2] explicit expected(in_place_t, il<L>, A&&...);
// [ 2] explicit expected(unexpect_t, il<L>, A&&...);
// [14] expected(allocator_arg_t, alloc, in_place_t, A&&...);
// [14] expected(allocator_arg_t, alloc, unexpect_t, A&&...);
// [ 2] ~expected();
// [13] expected<void, E> -- all of the above, where applicable
//
// MANIPULATORS
// [ 9] expected& operator=(const expected&);
// [ 9] expected& operator=(expected&&);
// [ 9] template <class U> expected& operator=(U&&);
// [ 9] template <class G> expected& operator=(const unexpected<G>&);
// [ 9] template <class G> expected& operator=(unexpected<G>&&);
// [ 2] template <class... A> T& emplace(A&&...);
// [ 2] template <class L, class... A> T& emplace(il<L>, A&&...);
// [13] void emplace();  // `void` specialization
// [ 8] void swap(expected&);
//
// ACCESSORS
// [ 4] explicit operator bool() const;
// [ 4] bool has_value() const;
// [ 4] const T *operator->() const;
// [ 4] T       *operator->();
// [ 4] const T&  operator*() const&;
// [ 4] T&        operator*() &;
// [ 4] const T&& operator*() const&&;
// [ 4] T&&       operator*() &&;
// [ 4] T&  value() &;  (and the three other ref-qualified overloads)
// [15] `value()` throws `bad_expected_access<E>`
// [13] void value() const&;  void value() &&;   // `void` specialization
// [ 4] E&  error() &;  (and the three other ref-qualified overloads)
// [ 4] T value_or(U&&) const&;   T value_or(U&&) &&;
// [ 4] E error_or(G&&) const&;   E error_or(G&&) &&;
// [14] allocator_type get_allocator() const;
// [12] auto and_then(F&&);  (four ref-qualified overloads)
// [12] auto or_else(F&&);   (four ref-qualified overloads)
// [12] auto transform(F&&); (four ref-qualified overloads)
// [12] auto transform_error(F&&); (four ref-qualified overloads)
// [12] the pre-C++17 monadic operations, whose return type is fixed
// [12] CONCERN: a pre-C++17 monadic call still works in C++17 and later
// [13] the monadic operations on `expected<void, E>`
//
// FREE FUNCTIONS
// [ 8] void swap(expected&, expected&);
// [ 6] bool operator==(const expected&, const expected<U, G>&);
// [ 6] bool operator==(const expected&, const U&);
// [ 6] bool operator==(const expected&, const unexpected<G>&);
// [ 6] the corresponding `operator!=` overloads
// ----------------------------------------------------------------------------
// [ 1] BREATHING TEST
// [ 3] TEST APPARATUS
// [ 5] PRINT AND OUTPUT OPERATOR: not applicable
// [10] BDEX STREAMING: not applicable (not `bslx`-aware)
// [16] EXCEPTION SAFETY AND STATE PRESERVATION
// [17] COMPONENT-PRIVATE TRAITS
// [18] CONCERN: `noexcept` SPECIFICATIONS (C++11 and later)
// [19] NEGATIVE TESTING
// [20] CONCERN: `constexpr` USABILITY (C++20 and later)
// [21] bsl::make_unexpected_error<T>(...);
// [22] CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TYPE
// [23] CONCERN: NEITHER TYPE IS NOTHROW MOVE CONSTRUCTIBLE
// [24] CONCERN: FORWARDING-REFERENCE ARGUMENTS ARE COPIED OR MOVED
// [25] CONCERN: EXPLICIT INSTANTIATION COMPILES
// [26] USAGE EXAMPLE
// [ *] CONCERN: no operation allocates from the default allocator unless
//      documented (enforced globally in `main`, and specifically in case 14)
// ============================================================================
// ============================================================================

// ============================================================================
//                     STANDARD BSL ASSERT TEST FUNCTION
// ----------------------------------------------------------------------------

namespace {

int testStatus = 0;

void aSsErT(bool condition, const char *message, int line)
{
    if (condition) {
        printf("Error " __FILE__ "(%d): %s    (failed)\n", line, message);
        fflush(stdout);
        if (testStatus >= 0 && testStatus <= 100)
            ++testStatus;
    }
}

}  // close unnamed namespace

// ============================================================================
//               STANDARD BSL TEST DRIVER MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT BSLS_BSLTESTUTIL_ASSERT
#define ASSERTV BSLS_BSLTESTUTIL_ASSERTV

#define LOOP_ASSERT BSLS_BSLTESTUTIL_LOOP_ASSERT
#define LOOP0_ASSERT BSLS_BSLTESTUTIL_LOOP0_ASSERT
#define LOOP1_ASSERT BSLS_BSLTESTUTIL_LOOP1_ASSERT
#define LOOP2_ASSERT BSLS_BSLTESTUTIL_LOOP2_ASSERT
#define LOOP3_ASSERT BSLS_BSLTESTUTIL_LOOP3_ASSERT
#define LOOP4_ASSERT BSLS_BSLTESTUTIL_LOOP4_ASSERT
#define LOOP5_ASSERT BSLS_BSLTESTUTIL_LOOP5_ASSERT
#define LOOP6_ASSERT BSLS_BSLTESTUTIL_LOOP6_ASSERT

#define Q BSLS_BSLTESTUTIL_Q    // Quote identifier literally.
#define P BSLS_BSLTESTUTIL_P    // Print identifier and value.
#define P_ BSLS_BSLTESTUTIL_P_  // P(X) without '\n'.
#define T_ BSLS_BSLTESTUTIL_T_  // Print a tab (w/o newline).
#define L_ BSLS_BSLTESTUTIL_L_  // current Line number

// ============================================================================
//                  NEGATIVE-TEST MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT_SAFE_PASS(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_PASS(EXPR)
#define ASSERT_SAFE_FAIL(EXPR) BSLS_ASSERTTEST_ASSERT_SAFE_FAIL(EXPR)
#define ASSERT_PASS(EXPR) BSLS_ASSERTTEST_ASSERT_PASS(EXPR)
#define ASSERT_FAIL(EXPR) BSLS_ASSERTTEST_ASSERT_FAIL(EXPR)
#define ASSERT_OPT_PASS(EXPR) BSLS_ASSERTTEST_ASSERT_OPT_PASS(EXPR)
#define ASSERT_OPT_FAIL(EXPR) BSLS_ASSERTTEST_ASSERT_OPT_FAIL(EXPR)

// ============================================================================
//                         USING DECLARATIONS
// ----------------------------------------------------------------------------

using namespace BloombergLP;

typedef bslmf::MovableRefUtil MoveUtil;

// ============================================================================
//                         EXPLICIT INSTANTIATIONS
// ----------------------------------------------------------------------------

// An explicit instantiation instantiates every non-template member, including
// allocator-extended constructors that a non-allocator-aware `bsl::expected`
// cannot call.  Each must still compile.  Instantiate one `bsl::expected` for
// each combination of allocator-aware and non-allocator-aware value and error
// types, with a `void` value type as well.  Test case 25 reports the result.

namespace bsl {

template class expected<int,         int>;
template class expected<int,         bsl::string>;
template class expected<bsl::string, int>;
template class expected<bsl::string, bsl::string>;
template class expected<void,        int>;
template class expected<void,        bsl::string>;

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
// In C++20, where special members are conditionally deleted, an explicit
// instantiation also compiles for a cv-qualified value type.
template class expected<const int,         int>;
template class expected<volatile int,      int>;
template class expected<const bsl::string, int>;
#endif

}  // close namespace bsl

// ============================================================================
//                         UTILITY CLASSES
// ----------------------------------------------------------------------------

/// Test utility class to track object lifecycle events
class LifecycleTracker {
  public:
    // CLASS DATA
    static int  s_numConstructions;
    static int  s_numCopyConstructions;
    static int  s_numMoveConstructions;
    static int  s_numCopyAssignments;
    static int  s_numMoveAssignments;
    static int  s_numDestructions;
    static bool s_verbose;

    // INSTANCE DATA
    int        d_value;
    int        d_id;
    static int s_nextId;

  public:
    // CLASS METHODS
    static void resetCounters();
    static void enableVerboseOutput(bool enable);
    static bool isVerboseEnabled();
    static void displayStatistics();

    static int numConstructions();
    static int numCopyConstructions();
    static int numMoveConstructions();
    static int numCopyAssignments();
    static int numMoveAssignments();
    static int numDestructions();

    // CREATORS
    explicit LifecycleTracker(int value = 0);
    LifecycleTracker(const LifecycleTracker& source);
    LifecycleTracker(bslmf::MovableRef<LifecycleTracker> source);
    ~LifecycleTracker();

    // MANIPULATORS
    LifecycleTracker& operator=(const LifecycleTracker& rhs);
    LifecycleTracker& operator=(bslmf::MovableRef<LifecycleTracker> rhs);
    void              updateValue(int newValue);

    // ACCESSORS
    int  getValue() const;
    int  getInstanceId() const;
    bool isEqual(const LifecycleTracker& other) const;
    bool isNotEqual(const LifecycleTracker& other) const;
};

// Static member variable definitions
int  LifecycleTracker::s_numConstructions     = 0;
int  LifecycleTracker::s_numCopyConstructions = 0;
int  LifecycleTracker::s_numMoveConstructions = 0;
int  LifecycleTracker::s_numCopyAssignments   = 0;
int  LifecycleTracker::s_numMoveAssignments   = 0;
int  LifecycleTracker::s_numDestructions      = 0;
int  LifecycleTracker::s_nextId               = 1;
bool LifecycleTracker::s_verbose              = false;

// ============================================================================
//                      LIFECYCLE TRACKER IMPLEMENTATION
// ----------------------------------------------------------------------------

// CLASS METHODS
void LifecycleTracker::resetCounters()
{
    s_numConstructions     = 0;
    s_numCopyConstructions = 0;
    s_numMoveConstructions = 0;
    s_numCopyAssignments   = 0;
    s_numMoveAssignments   = 0;
    s_numDestructions      = 0;
    s_nextId               = 1;
}

inline
void LifecycleTracker::enableVerboseOutput(bool enable)
{
    s_verbose = enable;
}

inline
bool LifecycleTracker::isVerboseEnabled()
{
    return s_verbose;
}

void LifecycleTracker::displayStatistics()
{
    printf("LifecycleTracker Statistics Summary:\n  Direct constructions: %d\n"
           "  Copy constructions: %d\n  Move constructions: %d\n  Copy "
           "assignments: %d\n  Move assignments: %d\n  Total destructions: "
           "%d\n",
           s_numConstructions,
           s_numCopyConstructions,
           s_numMoveConstructions,
           s_numCopyAssignments,
           s_numMoveAssignments,
           s_numDestructions);
}

int LifecycleTracker::numConstructions()
{
    return s_numConstructions;
}

int LifecycleTracker::numCopyConstructions()
{
    return s_numCopyConstructions;
}

int LifecycleTracker::numMoveConstructions()
{
    return s_numMoveConstructions;
}

int LifecycleTracker::numCopyAssignments()
{
    return s_numCopyAssignments;
}

int LifecycleTracker::numMoveAssignments()
{
    return s_numMoveAssignments;
}

int LifecycleTracker::numDestructions()
{
    return s_numDestructions;
}

// CREATORS
LifecycleTracker::LifecycleTracker(int value)
: d_value(value)
, d_id(s_nextId++)
{
    ++s_numConstructions;
    if (s_verbose) {
        printf("Direct construction: LifecycleTracker(%d) at address %p with "
               "instance_id=%d\n",
               d_value,
               static_cast<const void *>(this),
               d_id);
    }
}

LifecycleTracker::LifecycleTracker(const LifecycleTracker& source)
: d_value(source.d_value)
, d_id(s_nextId++)
{
    ++s_numCopyConstructions;
    if (s_verbose) {
        printf("Copy construction: LifecycleTracker(%d) at address %p from "
               "source at address %p with source_id=%d, new_instance_id=%d\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&source),
               source.d_id,
               d_id);
    }
}

LifecycleTracker::LifecycleTracker(bslmf::MovableRef<LifecycleTracker> source)
: d_value(MoveUtil::access(source).d_value)
, d_id(s_nextId++)
{
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction: LifecycleTracker(%d) at address %p from "
               "source at address %p with source_id=%d, new_instance_id=%d\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&MoveUtil::access(source)),
               MoveUtil::access(source).d_id,
               d_id);
    }
    MoveUtil::access(source).d_value = -999;  // Mark source as moved-from
}

LifecycleTracker::~LifecycleTracker()
{
    ++s_numDestructions;
    if (s_verbose) {
        printf("Destruction: LifecycleTracker(%d) at address %p%s with "
               "instance_id=%d\n",
               d_value,
               static_cast<const void *>(this),
               ((-999 == d_value) ? " (moved-from)" : ""),
               d_id);
    }
}

// MANIPULATORS
LifecycleTracker& LifecycleTracker::operator=(const LifecycleTracker& rhs)
{
    if (this != &rhs) {
        ++s_numCopyAssignments;
        int previousValue = d_value;
        if (s_verbose) {
            printf("Copy assignment: LifecycleTracker at address %p%s from "
                   "source at address %p%s, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d\n",
                   static_cast<const void *>(this),
                   ((-999 == d_value) ? " (moved-from)" : ""),
                   static_cast<const void *>(&rhs),
                   ((-999 == rhs.d_value) ? " (moved-from)" : ""),
                   d_id,
                   rhs.d_id,
                   previousValue,
                   rhs.d_value);
        }
        d_value = rhs.d_value;
    }
    return *this;
}

LifecycleTracker& LifecycleTracker::operator=(bslmf::MovableRef<
                                                         LifecycleTracker> rhs)
{
    if (this != &MoveUtil::access(rhs)) {
        ++s_numMoveAssignments;
        int previousValue = d_value;
        if (s_verbose) {
            printf("Move assignment: LifecycleTracker at address %p%s from "
                   "source at address %p%s, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d\n",
                   static_cast<const void *>(this),
                   ((-999 == d_value) ? " (moved-from)" : ""),
                   static_cast<const void *>(&MoveUtil::access(rhs)),
                   ((-999 == MoveUtil::access(
                                         rhs).d_value) ? " (moved-from)" : ""),
                   d_id,
                   MoveUtil::access(rhs).d_id,
                   previousValue,
                   MoveUtil::access(rhs).d_value);
        }
        d_value     = MoveUtil::access(rhs).d_value;
        MoveUtil::access(rhs).d_value = -999;  // Mark source as moved-from
    }
    return *this;
}

inline
void LifecycleTracker::updateValue(int newValue)
{
    d_value = newValue;
}

// ACCESSORS
inline
int LifecycleTracker::getValue() const
{
    return d_value;
}

inline
int LifecycleTracker::getInstanceId() const
{
    return d_id;
}

inline
bool LifecycleTracker::isEqual(const LifecycleTracker& other) const
{
    return d_value == other.d_value;
}

inline
bool LifecycleTracker::isNotEqual(const LifecycleTracker& other) const
{
    return !isEqual(other);
}

// This function family returns the associated allocator from the various
// Tracker types.  Note that since `LifecycleTracker` does not actually use an
// allocator, we return `nullptr`.
bslma::Allocator *getTrackerAllocator(const LifecycleTracker&)
{
    return 0;
}

// ============================================================================
//                   BSLMA LIFECYCLE TRACKER CLASS
// ============================================================================

/// Test utility class to track object lifecycle events for allocator-aware
/// types using the bslma::Allocator convention.
class BslmaLifecycleTracker {
  public:
    // CLASS DATA
    static int  s_numConstructions;
    static int  s_numCopyConstructions;
    static int  s_numMoveConstructions;
    static int  s_numCopyAssignments;
    static int  s_numMoveAssignments;
    static int  s_numDestructions;
    static bool s_verbose;

    // INSTANCE DATA
    int               d_value;
    int               d_id;
    bslma::Allocator *d_allocator_p;
    static int        s_nextId;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(BslmaLifecycleTracker,
                                   bslma::UsesBslmaAllocator);

    // CLASS METHODS
    static void resetCounters();
    static void enableVerboseOutput(bool enable);
    static bool isVerboseEnabled();
    static void displayStatistics();

    static int numConstructions();
    static int numCopyConstructions();
    static int numMoveConstructions();
    static int numCopyAssignments();
    static int numMoveAssignments();
    static int numDestructions();

    // CREATORS
    explicit BslmaLifecycleTracker(int               value          = 0,
                                   bslma::Allocator *basicAllocator = 0);
    BslmaLifecycleTracker(const BslmaLifecycleTracker&  source,
                          bslma::Allocator             *basicAllocator = 0);
    BslmaLifecycleTracker(bslmf::MovableRef<BslmaLifecycleTracker> source);
    BslmaLifecycleTracker(
                     bslmf::MovableRef<BslmaLifecycleTracker>  source,
                     bslma::Allocator                         *basicAllocator);
    ~BslmaLifecycleTracker();

    // MANIPULATORS
    BslmaLifecycleTracker& operator=(const BslmaLifecycleTracker& rhs);
    BslmaLifecycleTracker& operator=(
                                 bslmf::MovableRef<BslmaLifecycleTracker> rhs);
    void updateValue(int newValue);

    // ACCESSORS
    int               getValue() const;
    int               getInstanceId() const;
    bslma::Allocator *allocator() const;
    bool              isEqual(const BslmaLifecycleTracker& other) const;
    bool              isNotEqual(const BslmaLifecycleTracker& other) const;
};

// Static member variable definitions
int  BslmaLifecycleTracker::s_numConstructions     = 0;
int  BslmaLifecycleTracker::s_numCopyConstructions = 0;
int  BslmaLifecycleTracker::s_numMoveConstructions = 0;
int  BslmaLifecycleTracker::s_numCopyAssignments   = 0;
int  BslmaLifecycleTracker::s_numMoveAssignments   = 0;
int  BslmaLifecycleTracker::s_numDestructions      = 0;
int  BslmaLifecycleTracker::s_nextId               = 1;
bool BslmaLifecycleTracker::s_verbose              = false;

// ============================================================================
//                   BSLMA LIFECYCLE TRACKER IMPLEMENTATION
// ============================================================================

// CLASS METHODS
void BslmaLifecycleTracker::resetCounters()
{
    s_numConstructions     = 0;
    s_numCopyConstructions = 0;
    s_numMoveConstructions = 0;
    s_numCopyAssignments   = 0;
    s_numMoveAssignments   = 0;
    s_numDestructions      = 0;
    s_nextId               = 1;
}

inline
void BslmaLifecycleTracker::enableVerboseOutput(bool enable)
{
    s_verbose = enable;
}

inline
bool BslmaLifecycleTracker::isVerboseEnabled()
{
    return s_verbose;
}

void BslmaLifecycleTracker::displayStatistics()
{
    printf("BslmaLifecycleTracker Statistics Summary:\n  Direct "
           "constructions: %d\n  Copy constructions: %d\n  Move "
           "constructions: %d\n  Copy assignments: %d\n  Move assignments: "
           "%d\n  Total destructions: %d\n",
           s_numConstructions,
           s_numCopyConstructions,
           s_numMoveConstructions,
           s_numCopyAssignments,
           s_numMoveAssignments,
           s_numDestructions);
}

int BslmaLifecycleTracker::numConstructions()
{
    return s_numConstructions;
}

int BslmaLifecycleTracker::numCopyConstructions()
{
    return s_numCopyConstructions;
}

int BslmaLifecycleTracker::numMoveConstructions()
{
    return s_numMoveConstructions;
}

int BslmaLifecycleTracker::numCopyAssignments()
{
    return s_numCopyAssignments;
}

int BslmaLifecycleTracker::numMoveAssignments()
{
    return s_numMoveAssignments;
}

int BslmaLifecycleTracker::numDestructions()
{
    return s_numDestructions;
}

// CREATORS
BslmaLifecycleTracker::BslmaLifecycleTracker(int               value,
                                             bslma::Allocator *basicAllocator)
: d_value(value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(basicAllocator))
{
    ++s_numConstructions;
    if (s_verbose) {
        printf("Direct construction: BslmaLifecycleTracker(%d) at address %p "
               "with instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

BslmaLifecycleTracker::BslmaLifecycleTracker(
                                  const BslmaLifecycleTracker&  source,
                                  bslma::Allocator             *basicAllocator)
: d_value(source.d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(basicAllocator))
{
    ++s_numCopyConstructions;
    if (s_verbose) {
        printf("Copy construction: BslmaLifecycleTracker(%d) at address %p "
               "from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p, source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&source),
               source.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(source.d_allocator_p));
    }
}

BslmaLifecycleTracker::BslmaLifecycleTracker(
                               bslmf::MovableRef<BslmaLifecycleTracker> source)
: d_value(bslmf::MovableRefUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(bslmf::MovableRefUtil::access(source).d_allocator_p)
{
    BslmaLifecycleTracker& sourceRef = bslmf::MovableRefUtil::access(source);
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction: BslmaLifecycleTracker(%d) at address %p "
               "from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&sourceRef),
               sourceRef.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
    sourceRef.d_value = -999;  // Mark source as moved-from
}

BslmaLifecycleTracker::BslmaLifecycleTracker(
                      bslmf::MovableRef<BslmaLifecycleTracker>  source,
                      bslma::Allocator                         *basicAllocator)
: d_value(bslmf::MovableRefUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(basicAllocator))
{
    BslmaLifecycleTracker& sourceRef = bslmf::MovableRefUtil::access(source);
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction (with allocator): BslmaLifecycleTracker(%d) "
               "at address %p from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p, source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&sourceRef),
               sourceRef.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(sourceRef.d_allocator_p));
    }
    sourceRef.d_value = -999;  // Mark source as moved-from
}

BslmaLifecycleTracker::~BslmaLifecycleTracker()
{
    ++s_numDestructions;
    if (s_verbose) {
        printf("Destruction: BslmaLifecycleTracker(%d) at address %p with "
               "instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

// MANIPULATORS
BslmaLifecycleTracker& BslmaLifecycleTracker::operator=(
                                              const BslmaLifecycleTracker& rhs)
{
    if (this != &rhs) {
        ++s_numCopyAssignments;
        int previousValue = d_value;
        d_value           = rhs.d_value;
        // Note: Allocator is not propagated on copy assignment
        if (s_verbose) {
            printf("Copy assignment: BslmaLifecycleTracker at address %p from "
                   "source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&rhs),
                   d_id,
                   rhs.d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(rhs.d_allocator_p));
        }
    }
    return *this;
}

BslmaLifecycleTracker& BslmaLifecycleTracker::operator=(
                                  bslmf::MovableRef<BslmaLifecycleTracker> rhs)
{
    BslmaLifecycleTracker& rhsRef = bslmf::MovableRefUtil::access(rhs);
    if (this != &rhsRef) {
        ++s_numMoveAssignments;
        int previousValue = d_value;
        d_value           = rhsRef.d_value;
        // Note: Allocator is not propagated on move assignment
        if (s_verbose) {
            printf("Move assignment: BslmaLifecycleTracker at address %p from "
                   "source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&rhsRef),
                   d_id,
                   rhsRef.d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(rhsRef.d_allocator_p));
        }
        rhsRef.d_value = -999;  // Mark source as moved-from
    }
    return *this;
}

void BslmaLifecycleTracker::updateValue(int newValue)
{
    d_value = newValue;
}

// ACCESSORS
inline
int BslmaLifecycleTracker::getValue() const
{
    return d_value;
}

inline
int BslmaLifecycleTracker::getInstanceId() const
{
    return d_id;
}

inline
bslma::Allocator *BslmaLifecycleTracker::allocator() const
{
    return d_allocator_p;
}

inline
bool BslmaLifecycleTracker::isEqual(const BslmaLifecycleTracker& other) const
{
    return d_value == other.d_value;
}

inline
bool BslmaLifecycleTracker::isNotEqual(
                                      const BslmaLifecycleTracker& other) const
{
    return !isEqual(other);
}

// This function family returns the associated allocator from a
// `BslmaLifecycleTracker`.
bslma::Allocator *getTrackerAllocator(const BslmaLifecycleTracker& tracker)
{
    return tracker.allocator();
}

// ============================================================================
//                   BSL ALLOCATOR LIFECYCLE TRACKER CLASS
// ============================================================================

/// Test utility class to track object lifecycle events for allocator-aware
/// types using the trailing `bsl::allocator<>` convention.
class BslAllocatorLifecycleTracker {
  public:
    // CLASS DATA
    static int  s_numConstructions;
    static int  s_numCopyConstructions;
    static int  s_numMoveConstructions;
    static int  s_numCopyAssignments;
    static int  s_numMoveAssignments;
    static int  s_numDestructions;
    static bool s_verbose;

    // INSTANCE DATA
    int               d_value;
    int               d_id;
    bslma::Allocator *d_allocator_p;
    static int        s_nextId;

  public:
    // TYPES
    typedef bsl::allocator<> allocator_type;

    // CLASS METHODS
    static void resetCounters();
    static void enableVerboseOutput(bool enable);
    static bool isVerboseEnabled();
    static void displayStatistics();

    static int numConstructions();
    static int numCopyConstructions();
    static int numMoveConstructions();
    static int numCopyAssignments();
    static int numMoveAssignments();
    static int numDestructions();

    // CREATORS
    explicit BslAllocatorLifecycleTracker(
                             int            value     = 0,
                             allocator_type allocator = allocator_type());
    BslAllocatorLifecycleTracker(
                     const BslAllocatorLifecycleTracker& source,
                     allocator_type                      allocator =
                                                          allocator_type());
    BslAllocatorLifecycleTracker(bslmf::MovableRef<
                                         BslAllocatorLifecycleTracker> source);
    BslAllocatorLifecycleTracker(bslmf::MovableRef<
                                          BslAllocatorLifecycleTracker> source,
                                 allocator_type                 allocator);
    ~BslAllocatorLifecycleTracker();

    // MANIPULATORS
    BslAllocatorLifecycleTracker& operator=(
                                      const BslAllocatorLifecycleTracker& rhs);
    BslAllocatorLifecycleTracker& operator=(
                                           bslmf::MovableRef<
                                            BslAllocatorLifecycleTracker> rhs);
    void updateValue(int newValue);

    // ACCESSORS
    int            getValue() const;
    int            getInstanceId() const;
    allocator_type get_allocator() const;
    bool           isEqual(const BslAllocatorLifecycleTracker& other) const;
    bool           isNotEqual(const BslAllocatorLifecycleTracker& other) const;
};

// Static member variable definitions
int  BslAllocatorLifecycleTracker::s_numConstructions     = 0;
int  BslAllocatorLifecycleTracker::s_numCopyConstructions = 0;
int  BslAllocatorLifecycleTracker::s_numMoveConstructions = 0;
int  BslAllocatorLifecycleTracker::s_numCopyAssignments   = 0;
int  BslAllocatorLifecycleTracker::s_numMoveAssignments   = 0;
int  BslAllocatorLifecycleTracker::s_numDestructions      = 0;
int  BslAllocatorLifecycleTracker::s_nextId               = 1;
bool BslAllocatorLifecycleTracker::s_verbose              = false;

// ============================================================================
//                BSL ALLOCATOR LIFECYCLE TRACKER IMPLEMENTATION
// ============================================================================

// CLASS METHODS
void BslAllocatorLifecycleTracker::resetCounters()
{
    s_numConstructions     = 0;
    s_numCopyConstructions = 0;
    s_numMoveConstructions = 0;
    s_numCopyAssignments   = 0;
    s_numMoveAssignments   = 0;
    s_numDestructions      = 0;
    s_nextId               = 1;
}

inline
void BslAllocatorLifecycleTracker::enableVerboseOutput(bool enable)
{
    s_verbose = enable;
}

inline
bool BslAllocatorLifecycleTracker::isVerboseEnabled()
{
    return s_verbose;
}

void BslAllocatorLifecycleTracker::displayStatistics()
{
    printf("BslAllocatorLifecycleTracker Statistics Summary:\n  Direct "
           "constructions: %d\n  Copy constructions: %d\n  Move "
           "constructions: %d\n  Copy assignments: %d\n  Move assignments: "
           "%d\n  Total destructions: %d\n",
           s_numConstructions,
           s_numCopyConstructions,
           s_numMoveConstructions,
           s_numCopyAssignments,
           s_numMoveAssignments,
           s_numDestructions);
}

int BslAllocatorLifecycleTracker::numConstructions()
{
    return s_numConstructions;
}

int BslAllocatorLifecycleTracker::numCopyConstructions()
{
    return s_numCopyConstructions;
}

int BslAllocatorLifecycleTracker::numMoveConstructions()
{
    return s_numMoveConstructions;
}

int BslAllocatorLifecycleTracker::numCopyAssignments()
{
    return s_numCopyAssignments;
}

int BslAllocatorLifecycleTracker::numMoveAssignments()
{
    return s_numMoveAssignments;
}

int BslAllocatorLifecycleTracker::numDestructions()
{
    return s_numDestructions;
}

// CREATORS
BslAllocatorLifecycleTracker::BslAllocatorLifecycleTracker(
                                                      int            value,
                                                      allocator_type allocator)
: d_value(value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numConstructions;
    if (s_verbose) {
        printf("Direct construction: BslAllocatorLifecycleTracker(%d) at "
               "address %p with instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

BslAllocatorLifecycleTracker::BslAllocatorLifecycleTracker(
                                 const BslAllocatorLifecycleTracker& source,
                                 allocator_type                      allocator)
: d_value(source.d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numCopyConstructions;
    if (s_verbose) {
        printf("Copy construction: BslAllocatorLifecycleTracker(%d) at "
               "address %p from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p, source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&source),
               source.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(source.d_allocator_p));
    }
}

BslAllocatorLifecycleTracker::BslAllocatorLifecycleTracker(
                                         bslmf::MovableRef<
                                          BslAllocatorLifecycleTracker> source)
: d_value(MoveUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(MoveUtil::access(source).d_allocator_p)
{
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction: BslAllocatorLifecycleTracker(%d) at "
               "address %p from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&MoveUtil::access(source)),
               MoveUtil::access(source).d_id,
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
    MoveUtil::access(source).d_value = -999;  // Mark source as moved-from
}

BslAllocatorLifecycleTracker::BslAllocatorLifecycleTracker(
                                      bslmf::MovableRef<
                                          BslAllocatorLifecycleTracker> source,
                                      allocator_type                 allocator)
: d_value(MoveUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction (with allocator): "
               "BslAllocatorLifecycleTracker(%d) at address %p from source at "
               "address %p with source_id=%d, new_instance_id=%d, "
               "allocator=%p, source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&MoveUtil::access(source)),
               MoveUtil::access(source).d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(MoveUtil::access(
                                                       source).d_allocator_p));
    }
    MoveUtil::access(source).d_value = -999;  // Mark source as moved-from
}

BslAllocatorLifecycleTracker::~BslAllocatorLifecycleTracker()
{
    ++s_numDestructions;
    if (s_verbose) {
        printf("Destruction: BslAllocatorLifecycleTracker(%d) at address %p "
               "with instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

// MANIPULATORS
BslAllocatorLifecycleTracker& BslAllocatorLifecycleTracker::operator=(
                                       const BslAllocatorLifecycleTracker& rhs)
{
    if (this != &rhs) {
        ++s_numCopyAssignments;
        int previousValue = d_value;
        d_value           = rhs.d_value;
        // Note: Allocator is not propagated on copy assignment
        if (s_verbose) {
            printf("Copy assignment: BslAllocatorLifecycleTracker at address "
                   "%p from source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&rhs),
                   d_id,
                   rhs.d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(rhs.d_allocator_p));
        }
    }
    return *this;
}

BslAllocatorLifecycleTracker& BslAllocatorLifecycleTracker::operator=(
                                            bslmf::MovableRef<
                                             BslAllocatorLifecycleTracker> rhs)
{
    if (this != &MoveUtil::access(rhs)) {
        ++s_numMoveAssignments;
        int previousValue = d_value;
        d_value           = MoveUtil::access(rhs).d_value;
        // Note: Allocator is not propagated on move assignment
        if (s_verbose) {
            printf("Move assignment: BslAllocatorLifecycleTracker at address "
                   "%p from source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&MoveUtil::access(rhs)),
                   d_id,
                   MoveUtil::access(rhs).d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(MoveUtil::access(
                                                          rhs).d_allocator_p));
        }
        MoveUtil::access(rhs).d_value = -999;  // Mark source as moved-from
    }
    return *this;
}

void BslAllocatorLifecycleTracker::updateValue(int newValue)
{
    d_value = newValue;
}

// ACCESSORS
inline
int BslAllocatorLifecycleTracker::getValue() const
{
    return d_value;
}

inline
int BslAllocatorLifecycleTracker::getInstanceId() const
{
    return d_id;
}

inline
BslAllocatorLifecycleTracker::allocator_type
BslAllocatorLifecycleTracker::get_allocator() const
{
    return allocator_type(d_allocator_p);
}

inline
bool BslAllocatorLifecycleTracker::isEqual(
                               const BslAllocatorLifecycleTracker& other) const
{
    return d_value == other.d_value;
}

inline
bool BslAllocatorLifecycleTracker::isNotEqual(
                               const BslAllocatorLifecycleTracker& other) const
{
    return !isEqual(other);
}

// This function family returns the associated allocator from a
// `BslAllocatorLifeCycleTracker`.
bslma::Allocator *getTrackerAllocator(
                                   const BslAllocatorLifecycleTracker& tracker)
{
    return bslma::AllocatorUtil::adapt(tracker.get_allocator());
}

// ============================================================================
//                   ARG_T LIFECYCLE TRACKER CLASS
// ============================================================================

/// Test utility class to track object lifecycle events for allocator-aware
/// types using the leading `bsl::allocator_arg_t, bsl::allocator<>`
/// convention.
class ArgTLifecycleTracker {
  public:
    // CLASS DATA
    static int  s_numConstructions;
    static int  s_numCopyConstructions;
    static int  s_numMoveConstructions;
    static int  s_numCopyAssignments;
    static int  s_numMoveAssignments;
    static int  s_numDestructions;
    static bool s_verbose;

    // INSTANCE DATA
    int               d_value;
    int               d_id;
    bslma::Allocator *d_allocator_p;
    static int        s_nextId;

  public:
    // TYPES
    typedef bsl::allocator<> allocator_type;

    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(ArgTLifecycleTracker,
                                   BloombergLP::bslmf::UsesAllocatorArgT);

    // CLASS METHODS
    static void resetCounters();
    static void enableVerboseOutput(bool enable);
    static bool isVerboseEnabled();
    static void displayStatistics();

    static int numConstructions();
    static int numCopyConstructions();
    static int numMoveConstructions();
    static int numCopyAssignments();
    static int numMoveAssignments();
    static int numDestructions();

    // CREATORS

    /// Create an `ArgTLifecycleTracker` with the optionally specified `value`
    /// (defaulting to 0).  Note: this constructor does NOT take an
    /// allocator - the allocator_arg_t style requires explicit allocator
    /// passing.
    explicit ArgTLifecycleTracker(int value = 0);

    /// Create an `ArgTLifecycleTracker` with the specified `allocator` and
    /// optionally specified `value`.
    ArgTLifecycleTracker(bsl::allocator_arg_t,
                         allocator_type       allocator,
                         int                  value = 0);

    /// Create an `ArgTLifecycleTracker` by copying the specified `source`,
    /// using the specified `allocator`.
    ArgTLifecycleTracker(bsl::allocator_arg_t,
                         allocator_type              allocator,
                         const ArgTLifecycleTracker& source);

    /// Create an `ArgTLifecycleTracker` by moving from the specified `source`,
    /// using the specified `allocator`.
    ArgTLifecycleTracker(bsl::allocator_arg_t,
                         allocator_type         allocator,
                         bslmf::MovableRef<ArgTLifecycleTracker> source);

    /// Copy constructor (uses default allocator).
    ArgTLifecycleTracker(const ArgTLifecycleTracker& source);

    /// Move constructor (takes allocator from source).
    ArgTLifecycleTracker(bslmf::MovableRef<ArgTLifecycleTracker> source);

    ~ArgTLifecycleTracker();

    // MANIPULATORS
    ArgTLifecycleTracker& operator=(const ArgTLifecycleTracker& rhs);
    ArgTLifecycleTracker& operator=(bslmf::MovableRef<
                                                    ArgTLifecycleTracker> rhs);
    void                  updateValue(int newValue);

    // ACCESSORS
    int            getValue() const;
    int            getInstanceId() const;
    allocator_type get_allocator() const;
    bool           isEqual(const ArgTLifecycleTracker& other) const;
    bool           isNotEqual(const ArgTLifecycleTracker& other) const;
};

// Static member variable definitions
int  ArgTLifecycleTracker::s_numConstructions     = 0;
int  ArgTLifecycleTracker::s_numCopyConstructions = 0;
int  ArgTLifecycleTracker::s_numMoveConstructions = 0;
int  ArgTLifecycleTracker::s_numCopyAssignments   = 0;
int  ArgTLifecycleTracker::s_numMoveAssignments   = 0;
int  ArgTLifecycleTracker::s_numDestructions      = 0;
int  ArgTLifecycleTracker::s_nextId               = 1;
bool ArgTLifecycleTracker::s_verbose              = false;

// ============================================================================
//                   ARG_T LIFECYCLE TRACKER IMPLEMENTATION
// ============================================================================

// CLASS METHODS
void ArgTLifecycleTracker::resetCounters()
{
    s_numConstructions     = 0;
    s_numCopyConstructions = 0;
    s_numMoveConstructions = 0;
    s_numCopyAssignments   = 0;
    s_numMoveAssignments   = 0;
    s_numDestructions      = 0;
    s_nextId               = 1;
}

inline
void ArgTLifecycleTracker::enableVerboseOutput(bool enable)
{
    s_verbose = enable;
}

inline
bool ArgTLifecycleTracker::isVerboseEnabled()
{
    return s_verbose;
}

void ArgTLifecycleTracker::displayStatistics()
{
    printf("ArgTLifecycleTracker Statistics Summary:\n  Direct constructions: "
           "%d\n  Copy constructions: %d\n  Move constructions: %d\n  Copy "
           "assignments: %d\n  Move assignments: %d\n  Total destructions: "
           "%d\n",
           s_numConstructions,
           s_numCopyConstructions,
           s_numMoveConstructions,
           s_numCopyAssignments,
           s_numMoveAssignments,
           s_numDestructions);
}

int ArgTLifecycleTracker::numConstructions()
{
    return s_numConstructions;
}

int ArgTLifecycleTracker::numCopyConstructions()
{
    return s_numCopyConstructions;
}

int ArgTLifecycleTracker::numMoveConstructions()
{
    return s_numMoveConstructions;
}

int ArgTLifecycleTracker::numCopyAssignments()
{
    return s_numCopyAssignments;
}

int ArgTLifecycleTracker::numMoveAssignments()
{
    return s_numMoveAssignments;
}

int ArgTLifecycleTracker::numDestructions()
{
    return s_numDestructions;
}

// CREATORS
ArgTLifecycleTracker::ArgTLifecycleTracker(int value)
: d_value(value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::defaultAllocator())
{
    ++s_numConstructions;
    if (s_verbose) {
        printf("Direct construction: ArgTLifecycleTracker(%d) at address %p "
               "with instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

ArgTLifecycleTracker::ArgTLifecycleTracker(bsl::allocator_arg_t,
                                           allocator_type       allocator,
                                           int                  value)
: d_value(value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numConstructions;
    if (s_verbose) {
        printf("Direct construction (with allocator_arg): "
               "ArgTLifecycleTracker(%d) at address %p with instance_id=%d, "
               "allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

ArgTLifecycleTracker::ArgTLifecycleTracker(
                                         bsl::allocator_arg_t,
                                         allocator_type              allocator,
                                         const ArgTLifecycleTracker& source)
: d_value(source.d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numCopyConstructions;
    if (s_verbose) {
        printf("Copy construction (with allocator_arg): "
               "ArgTLifecycleTracker(%d) at address %p from source at address "
               "%p with source_id=%d, new_instance_id=%d, allocator=%p, "
               "source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&source),
               source.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(source.d_allocator_p));
    }
}

ArgTLifecycleTracker::ArgTLifecycleTracker(bsl::allocator_arg_t,
                                           allocator_type         allocator,
                                           bslmf::MovableRef<
                                                  ArgTLifecycleTracker> source)
: d_value(MoveUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::allocator(allocator.mechanism()))
{
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction (with allocator_arg): "
               "ArgTLifecycleTracker(%d) at address %p from source at address "
               "%p with source_id=%d, new_instance_id=%d, allocator=%p, "
               "source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&MoveUtil::access(source)),
               MoveUtil::access(source).d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(MoveUtil::access(
                                                       source).d_allocator_p));
    }
    MoveUtil::access(source).d_value = -999;  // Mark source as moved-from
}

ArgTLifecycleTracker::ArgTLifecycleTracker(const ArgTLifecycleTracker& source)
: d_value(source.d_value)
, d_id(s_nextId++)
, d_allocator_p(bslma::Default::defaultAllocator())
{
    ++s_numCopyConstructions;
    if (s_verbose) {
        printf("Copy construction: ArgTLifecycleTracker(%d) at address %p "
               "from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p, source_allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&source),
               source.d_id,
               d_id,
               static_cast<const void *>(d_allocator_p),
               static_cast<const void *>(source.d_allocator_p));
    }
}

ArgTLifecycleTracker::ArgTLifecycleTracker(bslmf::MovableRef<
                                                  ArgTLifecycleTracker> source)
: d_value(MoveUtil::access(source).d_value)
, d_id(s_nextId++)
, d_allocator_p(MoveUtil::access(source).d_allocator_p)
{
    ++s_numMoveConstructions;
    if (s_verbose) {
        printf("Move construction: ArgTLifecycleTracker(%d) at address %p "
               "from source at address %p with source_id=%d, "
               "new_instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               static_cast<const void *>(&MoveUtil::access(source)),
               MoveUtil::access(source).d_id,
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
    MoveUtil::access(source).d_value = -999;  // Mark source as moved-from
}

ArgTLifecycleTracker::~ArgTLifecycleTracker()
{
    ++s_numDestructions;
    if (s_verbose) {
        printf("Destruction: ArgTLifecycleTracker(%d) at address %p with "
               "instance_id=%d, allocator=%p\n",
               d_value,
               static_cast<const void *>(this),
               d_id,
               static_cast<const void *>(d_allocator_p));
    }
}

// MANIPULATORS
ArgTLifecycleTracker& ArgTLifecycleTracker::operator=(
                                               const ArgTLifecycleTracker& rhs)
{
    if (this != &rhs) {
        ++s_numCopyAssignments;
        int previousValue = d_value;
        d_value           = rhs.d_value;
        // Note: Allocator is not propagated on copy assignment
        if (s_verbose) {
            printf("Copy assignment: ArgTLifecycleTracker at address %p from "
                   "source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&rhs),
                   d_id,
                   rhs.d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(rhs.d_allocator_p));
        }
    }
    return *this;
}

ArgTLifecycleTracker& ArgTLifecycleTracker::operator=(
                                                    bslmf::MovableRef<
                                                     ArgTLifecycleTracker> rhs)
{
    if (this != &MoveUtil::access(rhs)) {
        ++s_numMoveAssignments;
        int previousValue = d_value;
        d_value           = MoveUtil::access(rhs).d_value;
        // Note: Allocator is not propagated on move assignment
        if (s_verbose) {
            printf("Move assignment: ArgTLifecycleTracker at address %p from "
                   "source at address %p, target_id=%d, source_id=%d, "
                   "previous_value=%d, assigned_value=%d, "
                   "target_allocator=%p, source_allocator=%p\n",
                   static_cast<const void *>(this),
                   static_cast<const void *>(&MoveUtil::access(rhs)),
                   d_id,
                   MoveUtil::access(rhs).d_id,
                   previousValue,
                   d_value,
                   static_cast<const void *>(d_allocator_p),
                   static_cast<const void *>(MoveUtil::access(
                                                          rhs).d_allocator_p));
        }
        MoveUtil::access(rhs).d_value = -999;  // Mark source as moved-from
    }
    return *this;
}

void ArgTLifecycleTracker::updateValue(int newValue)
{
    d_value = newValue;
}

// ACCESSORS
inline
int ArgTLifecycleTracker::getValue() const
{
    return d_value;
}

inline
int ArgTLifecycleTracker::getInstanceId() const
{
    return d_id;
}

inline
ArgTLifecycleTracker::allocator_type
ArgTLifecycleTracker::get_allocator() const
{
    return allocator_type(d_allocator_p);
}

inline
bool ArgTLifecycleTracker::isEqual(const ArgTLifecycleTracker& other) const
{
    return d_value == other.d_value;
}

inline
bool ArgTLifecycleTracker::isNotEqual(const ArgTLifecycleTracker& other) const
{
    return !isEqual(other);
}

// This function family returns the associated allocator from a
// `ArgTLifecycleTracker`.
bslma::Allocator *getTrackerAllocator(const ArgTLifecycleTracker& tracker)
{
    return bslma::AllocatorUtil::adapt(tracker.get_allocator());
}

// ============================================================================
//                     EXCEPTION-SAFETY TEST APPARATUS
// ----------------------------------------------------------------------------

/// Exception type thrown by the `Throwing*` test types below.
struct TestException {
    int d_value;  // value of the object whose operation threw

    explicit TestException(int value)
    : d_value(value)
    {
    }
};

/// Test type whose copy and move operations throw `TestException` once
/// `s_throwAfter` operations have completed.  Because the move constructor is
/// potentially throwing, `bsl::is_nothrow_move_constructible` is `false` for
/// this type, which selects the "restore the old alternative" branch of the
/// state-changing assignment operators.
class ThrowingValue {
  public:
    // CLASS DATA

    /// Number of copy/move operations remaining before the next such
    /// operation throws.  A negative value means "never throw".
    static int s_throwAfter;

    /// Number of live objects; used to detect leaked or doubly-destroyed
    /// objects after an exception.
    static int s_numLive;

  private:
    // DATA
    int d_value;

    // PRIVATE CLASS METHODS

    /// Throw a `TestException` carrying the specified `value` if the
    /// configured number of successful operations has been exhausted.
    static void maybeThrow(int value)
    {
        if (0 == s_throwAfter) {
            s_throwAfter = -1;
            BSLS_THROW(TestException(value));                          // THROW
        }
        if (s_throwAfter > 0) {
            --s_throwAfter;
        }
    }

  public:
    // CLASS METHODS

    /// Arm the throwing behaviour so that the operation performed after the
    /// specified `count` further successful operations throws.
    static void throwAfter(int count) { s_throwAfter = count; }

    /// Disarm the throwing behaviour.
    static void neverThrow() { s_throwAfter = -1; }

    /// Return the number of currently live objects of this type.
    static int numLive() { return s_numLive; }

    // CREATORS
    explicit ThrowingValue(int value = 0)
    : d_value(value)
    {
        ++s_numLive;
    }

    ThrowingValue(const ThrowingValue& original)
    : d_value(original.d_value)
    {
        maybeThrow(original.d_value);
        ++s_numLive;
    }

    ThrowingValue(bslmf::MovableRef<ThrowingValue> original)
    : d_value(MoveUtil::access(original).d_value)
    {
        maybeThrow(MoveUtil::access(original).d_value);
        MoveUtil::access(original).d_value = -1;
        ++s_numLive;
    }

    ~ThrowingValue() { --s_numLive; }

    // MANIPULATORS
    ThrowingValue& operator=(const ThrowingValue& rhs)
    {
        maybeThrow(rhs.d_value);
        d_value = rhs.d_value;
        return *this;
    }

    ThrowingValue& operator=(bslmf::MovableRef<ThrowingValue> rhs)
    {
        maybeThrow(MoveUtil::access(rhs).d_value);
        d_value     = MoveUtil::access(rhs).d_value;
        MoveUtil::access(rhs).d_value = -1;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

int ThrowingValue::s_throwAfter = -1;
int ThrowingValue::s_numLive    = 0;

bool operator==(const ThrowingValue& lhs, const ThrowingValue& rhs)
{
    return lhs.value() == rhs.value();
}

/// Test type whose move constructor sets its source to -1 and then, if armed,
/// throws `TestException`.  It shows what a throwing move leaves behind in
/// its source: no rollback can undo that change.
class SpoilingValue {
    // CLASS DATA
    static bool s_armed;  // `true` if the next move throws

    // DATA
    int d_value;

  public:
    // CLASS METHODS

    /// Make the next move construction throw, after spoiling its source.
    static void arm() { s_armed = true; }

    // CREATORS
    explicit SpoilingValue(int value)
    : d_value(value)
    {
    }

    SpoilingValue(const SpoilingValue& original)
    : d_value(original.d_value)
    {
    }

    SpoilingValue(bslmf::MovableRef<SpoilingValue> original)
    : d_value(MoveUtil::access(original).d_value)
    {
        MoveUtil::access(original).d_value = -1;
        if (s_armed) {
            s_armed = false;
            BSLS_THROW(TestException(d_value));                       // THROW
        }
    }

    // MANIPULATORS
    SpoilingValue& operator=(const SpoilingValue& rhs)
    {
        d_value = rhs.d_value;
        return *this;
    }

    SpoilingValue& operator=(bslmf::MovableRef<SpoilingValue> rhs)
    {
        d_value                       = MoveUtil::access(rhs).d_value;
        MoveUtil::access(rhs).d_value = -1;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

bool SpoilingValue::s_armed = false;

/// Test type whose copy constructor can throw but whose move constructor is
/// `noexcept`.  This selects the "build the new alternative first" branch of
/// the state-changing assignment operators.
class NothrowMovableValue {
  public:
    // TRAITS

    /// The move constructor is `noexcept`, which C++03 cannot see.
    BSLMF_NESTED_TRAIT_DECLARATION(NothrowMovableValue,
                                   bsl::is_nothrow_move_constructible);

    // CLASS DATA
    static int s_throwAfter;
    static int s_numLive;

  private:
    // DATA
    int d_value;

  public:
    // CLASS METHODS
    static void throwAfter(int count) { s_throwAfter = count; }
    static void neverThrow() { s_throwAfter = -1; }
    static int  numLive() { return s_numLive; }

    // CREATORS
    explicit NothrowMovableValue(int value = 0)
    : d_value(value)
    {
        if (0 == s_throwAfter) {
            s_throwAfter = -1;
            BSLS_THROW(TestException(value));                          // THROW
        }
        if (s_throwAfter > 0) {
            --s_throwAfter;
        }
        ++s_numLive;
    }

    NothrowMovableValue(const NothrowMovableValue& original)
    : d_value(original.d_value)
    {
        if (0 == s_throwAfter) {
            s_throwAfter = -1;
            BSLS_THROW(TestException(original.d_value));               // THROW
        }
        if (s_throwAfter > 0) {
            --s_throwAfter;
        }
        ++s_numLive;
    }

    NothrowMovableValue(bslmf::MovableRef<NothrowMovableValue> original)
                                                         BSLS_KEYWORD_NOEXCEPT
    : d_value(MoveUtil::access(original).d_value)
    {
        MoveUtil::access(original).d_value = -1;
        ++s_numLive;
    }

    ~NothrowMovableValue() { --s_numLive; }

    // MANIPULATORS
    /// Assign to this object the value of the specified `rhs`.  Note that
    /// these are written out rather than defaulted, because `= default` is
    /// not available in C++03; the bodies are what the compiler would
    /// otherwise have generated.
    NothrowMovableValue& operator=(const NothrowMovableValue& rhs)
    {
        d_value = rhs.d_value;
        return *this;
    }
    NothrowMovableValue& operator=(bslmf::MovableRef<NothrowMovableValue> rhs)
    {
        d_value = MoveUtil::access(rhs).d_value;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

int NothrowMovableValue::s_throwAfter = -1;
int NothrowMovableValue::s_numLive    = 0;

bool operator==(const NothrowMovableValue& lhs, const NothrowMovableValue& rhs)
{
    return lhs.value() == rhs.value();
}

                    // ===============================
                    // EMPLACE AND SWAP CONSTRAINT TYPES
                    // ===============================

/// Exception type thrown by `EmplaceValue`.
struct EmplaceFailure {
};

/// Allocator-aware test type whose plain constructor from `int` cannot throw,
/// but whose allocator-extended constructors throw `EmplaceFailure` whenever
/// `s_throw` is `true`, and whose move constructor is potentially throwing.
/// The plain constructor satisfies `emplace`'s constraint, but
/// `bsl::expected` builds the value with its allocator.
class EmplaceValue {

    // DATA
    int               d_value;
    bslma::Allocator *d_allocator_p;

    // PRIVATE CLASS METHODS

    /// Throw `EmplaceFailure` if `s_throw` is `true`.
    static void maybeThrow()
    {
        if (s_throw) {
            BSLS_THROW(EmplaceFailure());
        }
    }

  public:
    // CLASS DATA

    /// Whether every allocator-extended construction throws.  The failure
    /// persists until reset, so it also hits any rollback that builds a
    /// value.
    static bool s_throw;

    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(EmplaceValue, bslma::UsesBslmaAllocator);

    // CREATORS
    explicit EmplaceValue(int value) BSLS_KEYWORD_NOEXCEPT
    : d_value(value)
    , d_allocator_p(bslma::Default::defaultAllocator())
    {
    }

    EmplaceValue(int value, bslma::Allocator *basicAllocator)
    : d_value(value)
    , d_allocator_p(bslma::Default::allocator(basicAllocator))
    {
        maybeThrow();
    }

    EmplaceValue(const EmplaceValue&  original,
                 bslma::Allocator    *basicAllocator = 0)
    : d_value(original.d_value)
    , d_allocator_p(bslma::Default::allocator(basicAllocator))
    {
        maybeThrow();
    }

    EmplaceValue(bslmf::MovableRef<EmplaceValue>  original,
                 bslma::Allocator                *basicAllocator = 0)
                                     BSLS_KEYWORD_NOEXCEPT_SPECIFICATION(false)
    : d_value(MoveUtil::access(original).d_value)
    , d_allocator_p(bslma::Default::allocator(basicAllocator))
    {
        maybeThrow();
    }

    // MANIPULATORS
    EmplaceValue& operator=(const EmplaceValue& rhs)
    {
        d_value = rhs.d_value;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

bool EmplaceValue::s_throw = false;

/// Test type that can be neither copied nor moved.
struct Immovable {
    explicit Immovable(int) {}

  private:
    // NOT IMPLEMENTED
    Immovable(const Immovable&);
    Immovable& operator=(const Immovable&);
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
/// This test trait has a `value` of `true` if `emplace` can be called on a
/// modifiable `OBJ` with an `ARG` rvalue, and `false` otherwise.
template <class OBJ, class ARG, class = void>
struct HasEmplace : bsl::false_type {
};

template <class OBJ, class ARG>
struct HasEmplace<OBJ,
                  ARG,
                  decltype((void)std::declval<OBJ&>().emplace(
                                                     std::declval<ARG>()))>
: bsl::true_type {
};
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
                   // =================================
                   // TRIVIALLY MOVABLE MOVE-ONLY TYPES
                   // =================================

/// A move-only type whose move constructor is trivial.  Its copy constructor
/// is deleted, being suppressed by the declared move.
struct TrivialMoveOnly {
    int d_value;

    explicit TrivialMoveOnly(int value) : d_value(value) {}

    TrivialMoveOnly(TrivialMoveOnly&&) = default;
};

/// `TrivialMoveOnly` with a generic constructor that records -1.  If
/// `expected` ever builds this type from anything but another
/// `GreedyTrivialMoveOnly`, the value shows it.
struct GreedyTrivialMoveOnly {
    int d_value;

    explicit GreedyTrivialMoveOnly(int value) : d_value(value) {}

    template <class t_TYPE>
    explicit GreedyTrivialMoveOnly(t_TYPE&&) : d_value(-1) {}

    GreedyTrivialMoveOnly(GreedyTrivialMoveOnly&&) = default;
};
#endif

/// An allocator-aware type that is `noexcept`-constructible from `int`
/// without an allocator, and has no move constructor, so its move can throw.
/// Built with an allocator, as `bsl::expected` builds it, its construction
/// is not `noexcept`.
class AllocNothrowFromInt {
    // DATA
    bslma::Allocator *d_allocator_p;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocNothrowFromInt,
                                   bslma::UsesBslmaAllocator);

    // CREATORS
    AllocNothrowFromInt(int) BSLS_KEYWORD_NOEXCEPT                // IMPLICIT
    : d_allocator_p(0)
    {
    }

    AllocNothrowFromInt(int, bslma::Allocator *basicAllocator)
    : d_allocator_p(basicAllocator)
    {
    }

    AllocNothrowFromInt(const AllocNothrowFromInt&,
                        bslma::Allocator *basicAllocator = 0)
    : d_allocator_p(basicAllocator)
    {
    }

    // MANIPULATORS
    AllocNothrowFromInt& operator=(const AllocNothrowFromInt&)
    {
        return *this;
    }

    // ACCESSORS

    /// Return the allocator this object was built with, or 0 if none.
    bslma::Allocator *allocator() const { return d_allocator_p; }
};

                         // =====================
                         // IMMOVABLE RESULT TYPE
                         // =====================

/// A test type that can be neither copied nor moved, for checking that
/// `transform` and `transform_error` build a callable's prvalue result
/// directly in place.
class ImmovableResult {

    // DATA
    int d_value;

  private:
    // NOT IMPLEMENTED
    ImmovableResult(const ImmovableResult&);
    ImmovableResult& operator=(const ImmovableResult&);

  public:
    // CREATORS
    explicit ImmovableResult(int value) : d_value(value) {}

    // ACCESSORS
    int value() const { return d_value; }
};

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
/// A test type with a greedy constructor template that accepts anything and
/// records -1, and no copy or move constructor.  A `transform` that passes
/// anything but the callable's result to its constructor records -1.
struct GreedyResult {
    int d_value;

    explicit GreedyResult(int value) : d_value(value) {}

    template <class t_TYPE>
    explicit GreedyResult(t_TYPE&&) : d_value(-1) {}

    GreedyResult(const GreedyResult&) = delete;
    GreedyResult(GreedyResult&&)      = delete;
};

/// A test type like `GreedyResult`, but movable.
struct MovableGreedy {
    int d_value;

    explicit MovableGreedy(int value) : d_value(value) {}

    template <class t_TYPE>
    explicit MovableGreedy(t_TYPE&&) : d_value(-1) {}

    MovableGreedy(MovableGreedy&&) = default;
};

/// A movable test type that counts its moves.
struct MoveCountedResult {
    static int s_moves;

    int d_value;

    explicit MoveCountedResult(int value) : d_value(value) {}

    MoveCountedResult(MoveCountedResult&& original)
    : d_value(original.d_value)
    {
        ++s_moves;
    }

    MoveCountedResult(const MoveCountedResult&) = delete;
};

int MoveCountedResult::s_moves = 0;
#endif

                     // =============================
                     // NOTHROW-INITIALIZER-LIST TYPE
                     // =============================

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
/// A minimal type constructible from a `std::initializer_list<int>` without
/// throwing.  `emplace`, unlike the constructors, requires nothrow
/// construction (per the standard, so that it need not hold on to the old
/// value in case construction of the new one throws), so `bsl::vector` -- the
/// type used to exercise the constructors that take an initializer list --
/// cannot exercise `emplace`'s initializer-list overload; this type exists to
/// do so instead.
class NothrowInitListType {

    // DATA
    int d_first;
    int d_size;

  public:
    // CREATORS
    NothrowInitListType(std::initializer_list<int> il) BSLS_KEYWORD_NOEXCEPT
    : d_first(0 == il.size() ? 0 : *il.begin())
    , d_size(static_cast<int>(il.size()))
    {
    }

    // ACCESSORS
    int first() const { return d_first; }
    int size() const  { return d_size; }
};

/// A minimal allocator-aware type constructible from a
/// `std::initializer_list<int>` without throwing, which records the allocator
/// it was given.  It lets the `initializer_list` overloads, `emplace`'s
/// included, be exercised with an allocator-aware type.
class AllocInitListType {

    // DATA
    int               d_first;
    int               d_size;
    bslma::Allocator *d_allocator_p;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocInitListType,
                                   bslma::UsesBslmaAllocator);

    // CREATORS
    AllocInitListType(std::initializer_list<int>  il,
                      bslma::Allocator           *basicAllocator = 0)
                                                          BSLS_KEYWORD_NOEXCEPT
    : d_first(0 == il.size() ? 0 : *il.begin())
    , d_size(static_cast<int>(il.size()))
    , d_allocator_p(bslma::Default::allocator(basicAllocator))
    {
    }

    AllocInitListType(const AllocInitListType&  original,
                      bslma::Allocator         *basicAllocator = 0)
                                                          BSLS_KEYWORD_NOEXCEPT
    : d_first(original.d_first)
    , d_size(original.d_size)
    , d_allocator_p(bslma::Default::allocator(basicAllocator))
    {
    }

    // ACCESSORS
    bslma::Allocator *allocator() const { return d_allocator_p; }
    int first() const { return d_first; }
    int size() const  { return d_size; }
};
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

                        // ==========================
                        // ALLOCATOR-TRAIT TEST HELPER
                        // ==========================

/// This test trait has a `value` of `true` if the specified `t_TYPE` has a
/// member type named `allocator_type`, and `false` otherwise.  An
/// allocator-aware `bsl::expected` or `bsl::unexpected` has that member and a
/// non-allocator-aware one must not have it at all -- not even naming an
/// unusable placeholder -- so "is it there?" is the question to ask.
template <class t_TYPE>
struct HasAllocatorType {
  private:
    // PRIVATE TYPES
    typedef char YesType;
    struct NoType {
        char d_padding[2];
    };

    // PRIVATE CLASS METHODS
    template <class t_CANDIDATE>
    static YesType test(typename t_CANDIDATE::allocator_type *);
    template <class t_CANDIDATE>
    static NoType  test(...);

  public:
    // PUBLIC CLASS DATA
    static const bool value =
                        sizeof(test<t_TYPE>(0)) == sizeof(YesType);
};

template <class t_TYPE>
const bool HasAllocatorType<t_TYPE>::value;

                          // ======================
                          // MONADIC TEST APPARATUS
                          // ======================

/// Return an `expected<int, int>` holding twice the specified `value`.  Note
/// that this and the three functors below are written out rather than spelled
/// as lambdas, so that the monadic operations can be exercised in every
/// language mode.
struct DoubleIt {
    bsl::expected<int, int> operator()(int value) const
    {
        return bsl::expected<int, int>(2 * value);
    }
};

/// Return an engaged `expected<int, int>` holding 0, whatever error it is
/// given.
struct Rescue {
    bsl::expected<int, int> operator()(int) const
    {
        return bsl::expected<int, int>(0);
    }
};

/// Return three times the specified `value`.
struct Triple {
    int operator()(int value) const { return 3 * value; }
};

/// Return the negation of the specified `error`.
struct Negate {
    int operator()(int error) const { return -error; }
};

/// Return an `expected<LifecycleTracker, int>` wrapping the specified
/// `value`.  Takes `value` by value, so that a caller can observe, through
/// `LifecycleTracker`'s copy/move counters, whether it arrived by copy or by
/// move.
struct TrackerAndThen {
    bsl::expected<LifecycleTracker, int> operator()(
                                             LifecycleTracker value) const
    {
        return bsl::expected<LifecycleTracker, int>(
                                    bsl::in_place, MoveUtil::move(value));
    }
};

/// Return an engaged `expected<int, LifecycleTracker>` holding 0, whatever
/// error it is given.  Takes the error by value, for the same reason as
/// `TrackerAndThen`.
struct TrackerOrElse {
    bsl::expected<int, LifecycleTracker> operator()(LifecycleTracker) const
    {
        return bsl::expected<int, LifecycleTracker>(0);
    }
};

/// Return a copy of the value held by the specified `value`.  Takes `value`
/// by value, for the same reason as `TrackerAndThen`.
struct TrackerTransform {
    LifecycleTracker operator()(LifecycleTracker value) const
    {
        return LifecycleTracker(value.getValue());
    }
};

/// Return a copy of the value held by the specified `value`.  Takes `value`
/// by value, for the same reason as `TrackerAndThen`.
struct TrackerTransformError {
    LifecycleTracker operator()(LifecycleTracker value) const
    {
        return LifecycleTracker(value.getValue());
    }
};

// ============================================================================
//               `expected<void, E>` AND CONSTRAINT TEST APPARATUS
// ----------------------------------------------------------------------------

/// A type that is neither default constructible nor copyable.  The standard
/// imposes no default-constructibility or copyability requirement on the error
/// type of `expected<void, E>`, so this type is used to verify that this
/// implementation imposes none either.
class MoveOnlyError {
    // DATA
    int d_value;

  public:
    // CREATORS
    explicit MoveOnlyError(int value)
    : d_value(value)
    {
    }

    MoveOnlyError(const MoveOnlyError&) BSLS_KEYWORD_DELETED;
    MoveOnlyError(bslmf::MovableRef<MoveOnlyError> original)
                                                         BSLS_KEYWORD_NOEXCEPT
    : d_value(MoveUtil::access(original).d_value)
    {
        MoveUtil::access(original).d_value = -1;
    }

    // MANIPULATORS
    MoveOnlyError& operator=(const MoveOnlyError&) BSLS_KEYWORD_DELETED;
    MoveOnlyError& operator=(bslmf::MovableRef<MoveOnlyError> rhs)
                                                          BSLS_KEYWORD_NOEXCEPT
    {
        d_value     = MoveUtil::access(rhs).d_value;
        MoveUtil::access(rhs).d_value = -1;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
/// A callable accepting any arguments and returning a value-initialized
/// `t_RESULT`.  The monadic operations' constraint tests use it, so that the
/// callable itself never removes an overload.
template <class t_RESULT>
struct ReturnsDefault {
    template <class... t_ARGS>
    t_RESULT operator()(t_ARGS&&...) const
    {
        return t_RESULT();
    }
};

/// A callable accepting any arguments and returning a `t_RESULT` holding the
/// error `0`.
template <class t_RESULT>
struct ReturnsError {
    template <class... t_ARGS>
    t_RESULT operator()(t_ARGS&&...) const
    {
        return t_RESULT(bsl::unexpect, 0);
    }
};

/// Define a trait `HAS_NAME<t_OBJ, t_FUNC>` whose `value` is `true` if
/// `declval<t_OBJ>().NAME(declval<t_FUNC>())` is well formed in an immediate
/// context.
#define DEFINE_HAS_MONADIC(TRAIT, NAME)                                       \
    template <class t_OBJ, class t_FUNC, class = void>                        \
    struct TRAIT : bsl::false_type {                                          \
    };                                                                        \
    template <class t_OBJ, class t_FUNC>                                      \
    struct TRAIT<t_OBJ,                                                       \
                 t_FUNC,                                                      \
                 std::void_t<decltype(std::declval<t_OBJ>().NAME(             \
                     std::declval<t_FUNC>()))> > : bsl::true_type {           \
    }

DEFINE_HAS_MONADIC(HasAndThen, and_then);
DEFINE_HAS_MONADIC(HasOrElse, or_else);
DEFINE_HAS_MONADIC(HasTransform, transform);
DEFINE_HAS_MONADIC(HasTransformError, transform_error);

#undef DEFINE_HAS_MONADIC

/// Verify that each monadic operation participates in overload resolution
/// exactly when it can construct the alternative it propagates, using the
/// specified `t_MOVE_ONLY` -- a move-only type with no constructor from
/// `int` needed here -- as that alternative.
template <class t_MOVE_ONLY>
void testPropagationConstraints()
{
    typedef bsl::expected<int, t_MOVE_ONLY>  ErrorMoveOnly;
    typedef bsl::expected<t_MOVE_ONLY, int>  ValueMoveOnly;
    typedef bsl::expected<void, t_MOVE_ONLY> VoidMoveOnly;

    typedef ReturnsDefault<ErrorMoveOnly> AndThenF;
    typedef ReturnsError<ValueMoveOnly>   OrElseF;
    typedef ReturnsDefault<VoidMoveOnly>  VoidAndThenF;
    typedef ReturnsError<bsl::expected<void, int> > VoidOrElseF;
    typedef ReturnsDefault<int>           IntF;

    // `and_then` and `transform` propagate the error.

    ASSERT(!(HasAndThen<ErrorMoveOnly&, AndThenF>::value));
    ASSERT(!(HasAndThen<const ErrorMoveOnly&, AndThenF>::value));
    ASSERT(!(HasAndThen<const ErrorMoveOnly, AndThenF>::value));
    ASSERT( (HasAndThen<ErrorMoveOnly, AndThenF>::value));

    ASSERT(!(HasTransform<ErrorMoveOnly&, IntF>::value));
    ASSERT(!(HasTransform<const ErrorMoveOnly&, IntF>::value));
    ASSERT(!(HasTransform<const ErrorMoveOnly, IntF>::value));
    ASSERT( (HasTransform<ErrorMoveOnly, IntF>::value));

    ASSERT(!(HasAndThen<VoidMoveOnly&, VoidAndThenF>::value));
    ASSERT( (HasAndThen<VoidMoveOnly, VoidAndThenF>::value));
    ASSERT(!(HasTransform<VoidMoveOnly&, IntF>::value));
    ASSERT( (HasTransform<VoidMoveOnly, IntF>::value));

    // `or_else` and `transform_error` propagate the value.

    ASSERT(!(HasOrElse<ValueMoveOnly&, OrElseF>::value));
    ASSERT(!(HasOrElse<const ValueMoveOnly&, OrElseF>::value));
    ASSERT(!(HasOrElse<const ValueMoveOnly, OrElseF>::value));
    ASSERT( (HasOrElse<ValueMoveOnly, OrElseF>::value));

    ASSERT(!(HasTransformError<ValueMoveOnly&, IntF>::value));
    ASSERT(!(HasTransformError<const ValueMoveOnly&, IntF>::value));
    ASSERT(!(HasTransformError<const ValueMoveOnly, IntF>::value));
    ASSERT( (HasTransformError<ValueMoveOnly, IntF>::value));

    ASSERT( (HasOrElse<VoidMoveOnly&, VoidOrElseF>::value));
    ASSERT( (HasOrElse<const VoidMoveOnly&, VoidOrElseF>::value));
    ASSERT( (HasTransformError<VoidMoveOnly&, IntF>::value));
    ASSERT( (HasTransformError<const VoidMoveOnly&, IntF>::value));
}
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

/// An allocator-aware, `bslma::Allocator *`-taking type holding a
/// heap-allocated payload, used to give the `void` specialization of
/// `expected` an allocator-aware error type whose allocations are observable.
class AllocatingError {
    // DATA
    bslma::Allocator *d_allocator_p;
    int              *d_value_p;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocatingError, bslma::UsesBslmaAllocator);

    // CREATORS
    explicit AllocatingError(int value = 0, bslma::Allocator *ba = 0)
    : d_allocator_p(bslma::Default::allocator(ba))
    , d_value_p(0)
    {
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = value;
    }

    AllocatingError(const AllocatingError& original, bslma::Allocator *ba = 0)
    : d_allocator_p(bslma::Default::allocator(ba))
    , d_value_p(0)
    {
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = *original.d_value_p;
    }

    ~AllocatingError() { d_allocator_p->deallocate(d_value_p); }

    // MANIPULATORS
    AllocatingError& operator=(const AllocatingError& rhs)
    {
        *d_value_p = *rhs.d_value_p;
        return *this;
    }

    // ACCESSORS
    bslma::Allocator *allocator() const { return d_allocator_p; }
    int               value() const { return *d_value_p; }
};

bool operator==(const AllocatingError& lhs, const AllocatingError& rhs)
{
    return lhs.value() == rhs.value();
}

bool operator!=(const AllocatingError& lhs, const AllocatingError& rhs)
{
    return !(lhs == rhs);
}

                       // =========================
                       // class ThrowingAllocValue
                       // =========================

/// An allocator-aware type whose copy operations throw `TestException` once
/// `s_throwAfter` operations have completed, and that has no move
/// constructor of its own (so a move falls back to the throwing copy).
/// Neither the copy nor the (fallback) move is `noexcept`, so this type
/// selects the "stash and restore" reinit strategy -- the same one
/// `ThrowingValue` selects for a non-allocator-aware alternative.
class ThrowingAllocValue {

    // DATA
    bslma::Allocator *d_allocator_p;
    int              *d_value_p;

    // PRIVATE CLASS METHODS

    /// Throw a `TestException` carrying the specified `value` if the
    /// configured number of successful operations has been exhausted.
    static void maybeThrow(int value)
    {
        if (0 == s_throwAfter) {
            s_throwAfter = -1;
            BSLS_THROW(TestException(value));                          // THROW
        }
        if (s_throwAfter > 0) {
            --s_throwAfter;
        }
    }

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(ThrowingAllocValue,
                                   bslma::UsesBslmaAllocator);

    // CLASS DATA

    /// Number of copy operations remaining before the next one throws.  A
    /// negative value means "never throw".
    static int s_throwAfter;

    // CLASS METHODS

    /// Arm the throwing behaviour so that the operation performed after the
    /// specified `count` further successful operations throws.
    static void throwAfter(int count) { s_throwAfter = count; }

    /// Disarm the throwing behaviour.
    static void neverThrow() { s_throwAfter = -1; }

    // CREATORS
    explicit ThrowingAllocValue(int value = 0, bslma::Allocator *ba = 0)
    : d_allocator_p(bslma::Default::allocator(ba))
    , d_value_p(0)
    {
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = value;
    }

    ThrowingAllocValue(const ThrowingAllocValue&  original,
                       bslma::Allocator          *ba = 0)
    : d_allocator_p(bslma::Default::allocator(ba))
    , d_value_p(0)
    {
        maybeThrow(*original.d_value_p);
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = *original.d_value_p;
    }

    ~ThrowingAllocValue() { d_allocator_p->deallocate(d_value_p); }

    // MANIPULATORS
    ThrowingAllocValue& operator=(const ThrowingAllocValue& rhs)
    {
        maybeThrow(*rhs.d_value_p);
        *d_value_p = *rhs.d_value_p;
        return *this;
    }

    // ACCESSORS
    bslma::Allocator *allocator() const { return d_allocator_p; }
    int               value() const { return *d_value_p; }
};

int ThrowingAllocValue::s_throwAfter = -1;

// ============================================================================
//                      LIFECYCLE TRACKER TEST APPARATUS
// ----------------------------------------------------------------------------

template <class t_LIFECYCLETRACKER>
void testLifecycleTracker(bool verbose, bool veryVerbose, const char *typeName)
{
    typedef t_LIFECYCLETRACKER Tracker;

    if (verbose) {
        printf("Testing Lifecycle Tracker Type: %s\n"
               "=====================================\n",
               typeName);
    }

    if (veryVerbose) {
        printf("\tInitial state\n");
    }

    ASSERTV(typeName,
            Tracker::numConstructions(),
            0 == Tracker::numConstructions());
    ASSERTV(typeName,
            Tracker::numCopyConstructions(),
            0 == Tracker::numCopyConstructions());
    ASSERTV(typeName,
            Tracker::numMoveConstructions(),
            0 == Tracker::numMoveConstructions());
    ASSERTV(typeName,
            Tracker::numCopyAssignments(),
            0 == Tracker::numCopyAssignments());
    ASSERTV(typeName,
            Tracker::numMoveAssignments(),
            0 == Tracker::numMoveAssignments());
    ASSERTV(typeName,
            Tracker::numDestructions(),
            0 == Tracker::numDestructions());

    {
        if (veryVerbose) {
            printf("\tTesting direct construction\n");
        }
        Tracker obj;

        ASSERTV(typeName,
                Tracker::numConstructions(),
                1 == Tracker::numConstructions());
        ASSERTV(typeName,
                Tracker::numCopyConstructions(),
                0 == Tracker::numCopyConstructions());
        ASSERTV(typeName,
                Tracker::numMoveConstructions(),
                0 == Tracker::numMoveConstructions());
        ASSERTV(typeName,
                Tracker::numCopyAssignments(),
                0 == Tracker::numCopyAssignments());
        ASSERTV(typeName,
                Tracker::numMoveAssignments(),
                0 == Tracker::numMoveAssignments());
        ASSERTV(typeName,
                Tracker::numDestructions(),
                0 == Tracker::numDestructions());

        if (veryVerbose) {
            printf("\tTesting copy construction\n");
        }
        {
            Tracker copyObj(obj);

            ASSERTV(typeName,
                    Tracker::numConstructions(),
                    1 == Tracker::numConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyConstructions(),
                    1 == Tracker::numCopyConstructions());
            ASSERTV(typeName,
                    Tracker::numMoveConstructions(),
                    0 == Tracker::numMoveConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyAssignments(),
                    0 == Tracker::numCopyAssignments());
            ASSERTV(typeName,
                    Tracker::numMoveAssignments(),
                    0 == Tracker::numMoveAssignments());
            ASSERTV(typeName,
                    Tracker::numDestructions(),
                    0 == Tracker::numDestructions());
        }

        if (veryVerbose) {
            printf("\tAfter copy construction destruction\n");
        }
        ASSERTV(typeName,
                Tracker::numConstructions(),
                1 == Tracker::numConstructions());
        ASSERTV(typeName,
                Tracker::numCopyConstructions(),
                1 == Tracker::numCopyConstructions());
        ASSERTV(typeName,
                Tracker::numMoveConstructions(),
                0 == Tracker::numMoveConstructions());
        ASSERTV(typeName,
                Tracker::numCopyAssignments(),
                0 == Tracker::numCopyAssignments());
        ASSERTV(typeName,
                Tracker::numMoveAssignments(),
                0 == Tracker::numMoveAssignments());
        ASSERTV(typeName,
                Tracker::numDestructions(),
                1 == Tracker::numDestructions());

        if (veryVerbose) {
            printf("\tTesting move construction\n");
        }
        {
            Tracker moveObj(MoveUtil::move(obj));

            ASSERTV(typeName,
                    Tracker::numConstructions(),
                    1 == Tracker::numConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyConstructions(),
                    1 == Tracker::numCopyConstructions());
            ASSERTV(typeName,
                    Tracker::numMoveConstructions(),
                    1 == Tracker::numMoveConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyAssignments(),
                    0 == Tracker::numCopyAssignments());
            ASSERTV(typeName,
                    Tracker::numMoveAssignments(),
                    0 == Tracker::numMoveAssignments());
            ASSERTV(typeName,
                    Tracker::numDestructions(),
                    1 == Tracker::numDestructions());
        }

        if (veryVerbose) {
            printf("\tAfter move construction destruction\n");
        }
        ASSERTV(typeName,
                Tracker::numConstructions(),
                1 == Tracker::numConstructions());
        ASSERTV(typeName,
                Tracker::numCopyConstructions(),
                1 == Tracker::numCopyConstructions());
        ASSERTV(typeName,
                Tracker::numMoveConstructions(),
                1 == Tracker::numMoveConstructions());
        ASSERTV(typeName,
                Tracker::numCopyAssignments(),
                0 == Tracker::numCopyAssignments());
        ASSERTV(typeName,
                Tracker::numMoveAssignments(),
                0 == Tracker::numMoveAssignments());
        ASSERTV(typeName,
                Tracker::numDestructions(),
                2 == Tracker::numDestructions());

        if (veryVerbose) {
            printf("\tTesting copy and move assignments\n");
        }
        {
            Tracker obj2;

            ASSERTV(typeName,
                    Tracker::numConstructions(),
                    2 == Tracker::numConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyConstructions(),
                    1 == Tracker::numCopyConstructions());
            ASSERTV(typeName,
                    Tracker::numMoveConstructions(),
                    1 == Tracker::numMoveConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyAssignments(),
                    0 == Tracker::numCopyAssignments());
            ASSERTV(typeName,
                    Tracker::numMoveAssignments(),
                    0 == Tracker::numMoveAssignments());
            ASSERTV(typeName,
                    Tracker::numDestructions(),
                    2 == Tracker::numDestructions());

            obj2 = obj;

            ASSERTV(typeName,
                    Tracker::numConstructions(),
                    2 == Tracker::numConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyConstructions(),
                    1 == Tracker::numCopyConstructions());
            ASSERTV(typeName,
                    Tracker::numMoveConstructions(),
                    1 == Tracker::numMoveConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyAssignments(),
                    1 == Tracker::numCopyAssignments());
            ASSERTV(typeName,
                    Tracker::numMoveAssignments(),
                    0 == Tracker::numMoveAssignments());
            ASSERTV(typeName,
                    Tracker::numDestructions(),
                    2 == Tracker::numDestructions());

            obj2 = MoveUtil::move(obj);

            ASSERTV(typeName,
                    Tracker::numConstructions(),
                    2 == Tracker::numConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyConstructions(),
                    1 == Tracker::numCopyConstructions());
            ASSERTV(typeName,
                    Tracker::numMoveConstructions(),
                    1 == Tracker::numMoveConstructions());
            ASSERTV(typeName,
                    Tracker::numCopyAssignments(),
                    1 == Tracker::numCopyAssignments());
            ASSERTV(typeName,
                    Tracker::numMoveAssignments(),
                    1 == Tracker::numMoveAssignments());
            ASSERTV(typeName,
                    Tracker::numDestructions(),
                    2 == Tracker::numDestructions());
        }

        if (veryVerbose) {
            printf("\tAfter move construction destruction\n");
        }
        ASSERTV(typeName,
                Tracker::numConstructions(),
                2 == Tracker::numConstructions());
        ASSERTV(typeName,
                Tracker::numCopyConstructions(),
                1 == Tracker::numCopyConstructions());
        ASSERTV(typeName,
                Tracker::numMoveConstructions(),
                1 == Tracker::numMoveConstructions());
        ASSERTV(typeName,
                Tracker::numCopyAssignments(),
                1 == Tracker::numCopyAssignments());
        ASSERTV(typeName,
                Tracker::numMoveAssignments(),
                1 == Tracker::numMoveAssignments());
        ASSERTV(typeName,
                Tracker::numDestructions(),
                3 == Tracker::numDestructions());
    }

    if (veryVerbose) {
        printf("\tAfter all destructions\n");
    }
    ASSERTV(typeName,
            Tracker::numConstructions(),
            2 == Tracker::numConstructions());
    ASSERTV(typeName,
            Tracker::numCopyConstructions(),
            1 == Tracker::numCopyConstructions());
    ASSERTV(typeName,
            Tracker::numMoveConstructions(),
            1 == Tracker::numMoveConstructions());
    ASSERTV(typeName,
            Tracker::numCopyAssignments(),
            1 == Tracker::numCopyAssignments());
    ASSERTV(typeName,
            Tracker::numMoveAssignments(),
            1 == Tracker::numMoveAssignments());
    ASSERTV(typeName,
            Tracker::numDestructions(),
            4 == Tracker::numDestructions());

    Tracker::resetCounters();

    if (veryVerbose) {
        printf("\tAfter reset\n");
    }
    ASSERTV(typeName,
            Tracker::numConstructions(),
            0 == Tracker::numConstructions());
    ASSERTV(typeName,
            Tracker::numCopyConstructions(),
            0 == Tracker::numCopyConstructions());
    ASSERTV(typeName,
            Tracker::numMoveConstructions(),
            0 == Tracker::numMoveConstructions());
    ASSERTV(typeName,
            Tracker::numCopyAssignments(),
            0 == Tracker::numCopyAssignments());
    ASSERTV(typeName,
            Tracker::numMoveAssignments(),
            0 == Tracker::numMoveAssignments());
    ASSERTV(typeName,
            Tracker::numDestructions(),
            0 == Tracker::numDestructions());
}

// ============================================================================
//                      USAGE EXAMPLES WITH LIFECYCLE TRACKER
// ----------------------------------------------------------------------------

void demonstrateExpectedWithLifecycleTracking(bool verbose = true)
{
    if (verbose)
        printf("\nDEMONSTRATING bsl::expected WITH LIFECYCLE TRACKING"
               "\n===================================================\n");

    // Enable detailed lifecycle output
    LifecycleTracker::enableVerboseOutput(verbose);

    {
        printf(
              "\n--- Scenario: Creating expected with successful value ---\n");
        LifecycleTracker::resetCounters();

        bsl::expected<LifecycleTracker, int> successfulResult(
                                                         LifecycleTracker(42));
        ASSERT(successfulResult.has_value());
        ASSERT(42 == successfulResult->getValue());

        LifecycleTracker::displayStatistics();
    }

    {
        printf("\n--- Scenario: Creating expected with direct construction "
               "---\n");
        LifecycleTracker::resetCounters();

        bsl::expected<LifecycleTracker, int> successfulResult(bsl::in_place,
                                                              42);
        ASSERT(successfulResult.has_value());
        ASSERT(42 == successfulResult->getValue());

        LifecycleTracker::displayStatistics();
    }

    {
        if (verbose) {
            printf("\n--- Scenario: Creating expected with "
                   "make_unexpected_error ---\n");
        }
        LifecycleTracker::resetCounters();

        // Note that there is no corresponding helper for the value state:
        // `expected`'s `in_place_t` constructor is `explicit` (as the
        // standard requires), so a braced-init-list of the form
        // `{bsl::in_place, ...}` cannot be used in the copy-initialization
        // contexts -- `return` statements in particular -- that such a
        // helper would exist to serve.
        bsl::expected<LifecycleTracker, int> errorResult =
                           bsl::make_unexpected_error<LifecycleTracker>(-1);
        ASSERT(!errorResult.has_value());
        ASSERT(-1 == errorResult.error());

        if (verbose) {
            LifecycleTracker::displayStatistics();
        }
    }

    {
        printf("\n--- Scenario: Creating expected with error condition ---\n");
        LifecycleTracker::resetCounters();

        bsl::expected<LifecycleTracker, int> errorResult(bsl::unexpect, 404);
        ASSERT(!errorResult.has_value());
        ASSERT(404 == errorResult.error());

        LifecycleTracker::displayStatistics();
    }

    {
        printf("\n--- Scenario: Move construction behavior ---\n");
        LifecycleTracker::resetCounters();

        bsl::expected<LifecycleTracker, int> original(bsl::in_place, 200);
        bsl::expected<LifecycleTracker, int> movedResult(MoveUtil::move(
                                                                    original));

        ASSERT(movedResult.has_value());
        ASSERT(200 == movedResult->getValue());

        LifecycleTracker::displayStatistics();
    }

    {
        printf("\n--- Scenario: Assignment operations ---\n");
        LifecycleTracker::resetCounters();

        bsl::expected<LifecycleTracker, int> target(bsl::in_place, 300);
        bsl::expected<LifecycleTracker, int> source(bsl::in_place, 400);

        printf("State before copy assignment:\n");
        LifecycleTracker::displayStatistics();

        target = source;  // Perform copy assignment

        printf("State after copy assignment:\n");
        ASSERT(target.has_value() && source.has_value());
        ASSERT(target->getValue() == source->getValue());

        LifecycleTracker::displayStatistics();
    }

    printf("\n--- Cleanup and reset ---\n");
    LifecycleTracker::enableVerboseOutput(false);
    LifecycleTracker::resetCounters();
}

void demonstrateExpectedWithBslmaLifecycleTracking(bool verbose,
                                                   bool veryVeryVeryVerbose)
{
    if (verbose)
        printf(
              "\nDEMONSTRATING bsl::expected WITH BSLMA LIFECYCLE TRACKING"
              "\n=========================================================\n");

    bslma::TestAllocator ta("test", veryVeryVeryVerbose);

    // Enable detailed lifecycle output
    BslmaLifecycleTracker::enableVerboseOutput(verbose);

    {
        if (verbose) {
            printf("\n--- Scenario: Creating expected with successful value "
                   "---\n");
        }
        BslmaLifecycleTracker::resetCounters();

        bsl::expected<BslmaLifecycleTracker, int> successfulResult(
                                                           bsl::allocator_arg,
                                                     bsl::allocator<char>(&ta),
                                                           bsl::in_place,
                                                           42);
        ASSERT(successfulResult.has_value());
        ASSERT(42 == successfulResult->getValue());
        ASSERT(&ta == successfulResult->allocator());

        BslmaLifecycleTracker::displayStatistics();
    }

    {
        if (verbose) {
            printf("\n--- Scenario: Creating expected with error condition "
                   "---\n");
        }
        BslmaLifecycleTracker::resetCounters();

        bsl::expected<BslmaLifecycleTracker, int> errorResult(bsl::unexpect,
                                                              404);

        ASSERTV(errorResult.has_value(), !errorResult.has_value());
        ASSERTV(errorResult.error(), 404 == errorResult.error());
        ASSERTV(bslma::Default::defaultAllocator(),
                bslma::AllocatorUtil::adapt(errorResult.get_allocator()),
                bslma::Default::defaultAllocator() ==
                    bslma::AllocatorUtil::adapt(errorResult.get_allocator()));

        BslmaLifecycleTracker::displayStatistics();
    }

    {
        if (verbose) {
            printf("\n--- Scenario: Move construction behavior ---\n");
        }
        BslmaLifecycleTracker::resetCounters();

        bsl::expected<BslmaLifecycleTracker, int> original(bsl::allocator_arg,
                                                     bsl::allocator<char>(&ta),
                                                           bsl::in_place,
                                                           200);
        bsl::expected<BslmaLifecycleTracker, int> movedResult(
                                                          MoveUtil::move(
                                                                    original));

        ASSERT(movedResult.has_value());
        ASSERT(200 == movedResult->getValue());
        ASSERT(&ta == movedResult->allocator());

        BslmaLifecycleTracker::displayStatistics();
    }

    {
        if (verbose) {
            printf("\n--- Scenario: Assignment operations ---\n");
        }
        BslmaLifecycleTracker::resetCounters();

        bsl::expected<BslmaLifecycleTracker, int> target(bsl::allocator_arg,
                                                     bsl::allocator<char>(&ta),
                                                         bsl::in_place,
                                                         300);
        bsl::expected<BslmaLifecycleTracker, int> source(bsl::allocator_arg,
                                                     bsl::allocator<char>(&ta),
                                                         bsl::in_place,
                                                         400);

        printf("State before copy assignment:\n");
        BslmaLifecycleTracker::displayStatistics();

        target = source;  // Perform copy assignment

        printf("State after copy assignment:\n");
        ASSERT(target.has_value() && source.has_value());
        ASSERT(target->getValue() == source->getValue());

        BslmaLifecycleTracker::displayStatistics();
    }

    {
        if (verbose) {
            printf("\n--- Scenario: Testing allocator propagation ---\n");
        }
        BslmaLifecycleTracker::resetCounters();

        bslma::TestAllocator ta1("allocator1", veryVeryVeryVerbose);
        bslma::TestAllocator ta2("allocator2", veryVeryVeryVerbose);

        bsl::expected<BslmaLifecycleTracker, int> obj1(bsl::allocator_arg,
                                                    bsl::allocator<char>(&ta1),
                                                       bsl::in_place,
                                                       500);
        ASSERT(&ta1 == obj1->allocator());

        // Copy construction with different allocator
        bsl::expected<BslmaLifecycleTracker, int> obj2(bsl::allocator_arg,
                                                    bsl::allocator<char>(&ta2),
                                                       bsl::in_place,
                                                       *obj1);
        ASSERT(&ta2 == obj2->allocator());
        ASSERT(obj1->getValue() == obj2->getValue());

        printf("Allocator 1 bytes in use: %lld\n", ta1.numBytesInUse());
        printf("Allocator 2 bytes in use: %lld\n", ta2.numBytesInUse());

        BslmaLifecycleTracker::displayStatistics();
    }

    if (verbose) {
        printf("\n--- Cleanup and reset ---\n");
    }
    BslmaLifecycleTracker::enableVerboseOutput(false);
    BslmaLifecycleTracker::resetCounters();
}

// Example 0
bsl::expected<bsl::string, int> func(bool succeed)
{
    if (succeed) {
        return bsl::expected<bsl::string, int>(bsl::in_place, "Success");
    }
    else {
        return bsl::expected<bsl::string, int>(bsl::unexpect_t(), -1);
    }
}

// Example 1

// Suppose we have a function in the usual BDE style: it loads its result into
// an output parameter and returns 0 on success, and a non-zero error code
// otherwise.
/// Load into the specified `result` the `int` value of the specified
/// null-terminated string `str`.  Return 0 on success, and a non-zero
/// value, with no effect on `result`, if `str` does not hold an `int`.
int parseInt(int *result, const char *str)
{
    char *end = 0;

    errno = 0;
    const long value = strtol(str, &end, 10);

    if (end == str || '\0' != *end) {
        return 1;                                                     // RETURN
    }
    if (ERANGE == errno || value < INT_MIN || value > INT_MAX) {
        return 2;                                                     // RETURN
    }
    *result = static_cast<int>(value);
    return 0;
}

// Then, we wrap it in a function that returns a `bsl::expected<int, int>`,
// holding the parsed value on success, and the error code on failure:
/// Return the `int` value of the specified null-terminated string `str`,
/// or the non-zero error code from `parseInt` if `str` does not hold an
/// `int`.
bsl::expected<int, int> parseIntExpected(const char *str)
{
    int       value;
    const int rc = parseInt(&value, str);

    if (0 != rc) {
        return bsl::unexpected<int>(rc);                              // RETURN
    }
    return value;
}

// Next, we call it and check which of the two the result holds:
void example1()
{
    bsl::expected<int, int> result = parseIntExpected("123");
    ASSERT(result);
    ASSERT(123 == *result);

    bsl::expected<int, int> result2 = parseIntExpected("abc");
    ASSERT(!result2);
    ASSERT(1 == result2.error());
// Finally, `value()` on an object holding an error throws a
// `bsl::bad_expected_access` carrying that error:
#ifdef BDE_BUILD_TARGET_EXC
    BSLS_TRY {
        int value = result2.value();  // throws
        ASSERT(123 == value);         // not reached
    }
    BSLS_CATCH(const bsl::bad_expected_access<int>& e) {
        ASSERT(1 == e.error());
    }
#endif
}

// Example 2

// A `bsl::expected<bsl::string, bsl::string>` is allocator-aware, so it can be
// passed an allocator, which it passes to whichever string it holds.  First,
// we write a function that returns either the specified name or an error
// message, using the specified allocator in both cases:
/// Return the specified `name`, or an error message if `name` is null or
/// empty, using the specified `allocator` to supply memory.
bsl::expected<bsl::string, bsl::string> checkName(
                                           const char           *name,
                                           bsl::allocator<char>  allocator)
{
    typedef bsl::expected<bsl::string, bsl::string> Result;

    if (!name || '\0' == *name) {
        // Returning a `bsl::unexpected` here would use the default
        // allocator.  `bsl::make_unexpected_error` uses `allocator`.  Both
        // types are named explicitly; deducing the error type from a
        // string literal would deduce `const char *`, not `bsl::string`.

        return bsl::make_unexpected_error<bsl::string, bsl::string>(
                                                      bsl::allocator_arg,
                                                      allocator,
                                                      "Missing name");
    }
    return Result(bsl::allocator_arg, allocator, name);
}

// Then, we call `checkName` with a test allocator, and check that each result
// uses it, whichever of the two strings it holds:
void example2()
{
    bslma::TestAllocator alloc;

    bsl::expected<bsl::string, bsl::string> result1 = checkName("Alice",
                                                                &alloc);
    ASSERT(result1.has_value());
    ASSERT("Alice" == result1.value());
    ASSERT(&alloc == result1.get_allocator().mechanism());
    ASSERT(&alloc == result1.value().get_allocator().mechanism());

    bsl::expected<bsl::string, bsl::string> result2 = checkName(0, &alloc);
    ASSERT(!result2.has_value());
    ASSERT("Missing name" == result2.error());
    ASSERT(&alloc == result2.get_allocator().mechanism());
    ASSERT(&alloc == result2.error().get_allocator().mechanism());

    bsl::expected<bsl::string, bsl::string> result3 = checkName("", &alloc);
    ASSERT(!result3.has_value());
    ASSERT("Missing name" == result3.error());
    ASSERT(&alloc == result3.get_allocator().mechanism());
    ASSERT(&alloc == result3.error().get_allocator().mechanism());
}

// ============================================================================
//                     MAKE_UNEXPECTED TEST APPARATUS
// ----------------------------------------------------------------------------

/// Return a `bsl::expected<int, int>` holding the error described by the
/// specified `code`, via `bsl::make_unexpected_error`.
bsl::expected<int, int> expectedViaMakeUnexpected(int code)
{
    return bsl::make_unexpected_error<int>(code);
}

/// Exercise `bsl::expected<VALUE, int>`, where the (template parameter)
/// `VALUE` is a cv-qualified object type, with the specified distinct values
/// `v1` and `v2`.  Assignment is not exercised: a cv-qualified value cannot
/// be assigned.
template <class VALUE>
void testCvValueType(const typename bsl::remove_cv<VALUE>::type& v1,
                     const typename bsl::remove_cv<VALUE>::type& v2)
{
    typedef bsl::expected<VALUE, int> Obj;

    Obj       mA(v1);
    const Obj B(bsl::in_place, v2);
    const Obj C(bsl::unexpect, 3);
    const Obj D(mA);

    ASSERT(mA.has_value());
    ASSERT(v1 == *mA);
    ASSERT(v2 == B.value());
    ASSERT(!C.has_value());
    ASSERT(3 == C.error());
    ASSERT(D == mA);
    ASSERT(!(B == mA));
    ASSERT(mA == v1);
    ASSERT(C == bsl::unexpected<int>(3));
    ASSERT(v1 == C.value_or(v1));

}

/// Test type whose copy from a `const` lvalue cannot throw, but whose move
/// from a mutable rvalue may, and spoils its source.  A `const` value of this
/// type must be copied, never moved, so a move counted on one is a defect.
class ConstSensitive {
    // DATA
    int d_value;

  public:
    // CLASS DATA
    static int s_copies;
    static int s_moves;

    // CREATORS
    explicit ConstSensitive(int value)
    : d_value(value)
    {
    }

    ConstSensitive(const ConstSensitive& original) BSLS_KEYWORD_NOEXCEPT
    : d_value(original.d_value)
    {
        ++s_copies;
    }

    ConstSensitive(bslmf::MovableRef<ConstSensitive> original)
    : d_value(MoveUtil::access(original).d_value)
    {
        MoveUtil::access(original).d_value = -1;
        ++s_moves;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

int ConstSensitive::s_copies = 0;
int ConstSensitive::s_moves  = 0;

/// Test type that counts copies from plain and from `volatile` sources
/// separately.  A `volatile` value of this type must be copied as one.
class VolatileSensitive {
  public:
    // CLASS DATA
    static int s_plain;
    static int s_volatile;

    // CREATORS
    VolatileSensitive() {}

    VolatileSensitive(const VolatileSensitive&) { ++s_plain; }

    VolatileSensitive(const volatile VolatileSensitive&) { ++s_volatile; }
};

int VolatileSensitive::s_plain    = 0;
int VolatileSensitive::s_volatile = 0;

/// Verify that `bsl::expected` reads a cv-qualified value with its
/// qualification whenever it copies, moves, or returns it by value.
void testCvSourceQualification()
{
    {
        typedef bsl::expected<const ConstSensitive, int> Obj;

        ConstSensitive::s_copies = 0;
        ConstSensitive::s_moves  = 0;

        Obj mA(bsl::in_place, 7);
        Obj mB(MoveUtil::move(mA));

        ASSERTV(mA->value(), 7 == mA->value());
        ASSERTV(mB->value(), 7 == mB->value());
        ASSERTV(ConstSensitive::s_copies, 1 == ConstSensitive::s_copies);
        ASSERTV(ConstSensitive::s_moves,  0 == ConstSensitive::s_moves);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
        ASSERT(bsl::is_nothrow_move_constructible<Obj>::value);
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        ConstSensitive::s_copies = 0;

        const ConstSensitive R =
                      MoveUtil::move(mA).value_or(ConstSensitive(0));

        ASSERTV(R.value(),   7 == R.value());
        ASSERTV(mA->value(), 7 == mA->value());
        ASSERTV(ConstSensitive::s_moves, 0 == ConstSensitive::s_moves);
#endif
    }
    {
        typedef bsl::expected<volatile VolatileSensitive, int> Obj;

        Obj mA(bsl::in_place);

        VolatileSensitive::s_plain    = 0;
        VolatileSensitive::s_volatile = 0;

        const Obj B(mA);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
        // `value_or` returns the value type without `volatile`: a `volatile`
        // return type is deprecated.  A class prvalue keeps its
        // qualification, so this type shows it.
        BSLMF_ASSERT((bsl::is_same<decltype(B.value_or(VolatileSensitive())),
                                   VolatileSensitive>::value));
#endif

#if BSLS_COMPILERFEATURES_CPLUSPLUS >= 201703L
        // `value_or` returns a `volatile` prvalue.  Before C++17 that would
        // be copied, and a `volatile` rvalue binds no copy constructor.
        const VolatileSensitive V = B.value_or(VolatileSensitive());
        (void)V;
#endif

        ASSERTV(VolatileSensitive::s_plain, 0 == VolatileSensitive::s_plain);
        ASSERTV(VolatileSensitive::s_volatile,
                0 < VolatileSensitive::s_volatile);
    }
}

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
/// An allocator-aware type that can be neither copied nor moved, taking its
/// allocator after a leading `bsl::allocator_arg_t`.
class AllocImmovable {
    // DATA
    bsl::allocator<char> d_allocator;
    int                  d_value;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocImmovable,
                                   bslma::UsesBslmaAllocator);
    BSLMF_NESTED_TRAIT_DECLARATION(AllocImmovable, bslmf::UsesAllocatorArgT);

    // TYPES
    typedef bsl::allocator<char> allocator_type;

    // CREATORS
    explicit AllocImmovable(int value = 0)
    : d_allocator()
    , d_value(value)
    {
    }

    AllocImmovable(bsl::allocator_arg_t, allocator_type allocator)
    : d_allocator(allocator)
    , d_value(0)
    {
    }

    AllocImmovable(bsl::allocator_arg_t, allocator_type allocator, int value)
    : d_allocator(allocator)
    , d_value(value)
    {
    }

    AllocImmovable(const AllocImmovable&) = delete;
    AllocImmovable(AllocImmovable&&)      = delete;

    // ACCESSORS
    allocator_type get_allocator() const { return d_allocator; }
    int            value() const { return d_value; }
};

/// Exercise `bsl::expected` with payload categories the `bsltf` types do not
/// cover: payloads that take their allocator after a leading
/// `bsl::allocator_arg_t`, an allocator-aware immovable payload, and a
/// non-allocator-aware move-only payload, each in the value, error, and
/// `void`-error positions.
void testOtherPayloadCategories()
{
    bslma::TestAllocator oa("object");

    // A leading-allocator payload: `bsl::expected` itself.

    typedef bsl::expected<bsl::string, int>                  Leading;
    typedef bsl::expected<bsltf::MoveOnlyAllocTestType, int> MoveLeading;

    const char *const TEXT = "a string long enough to need an allocation";
    {
        bsl::expected<Leading, int> mV(bsl::allocator_arg,
                                       &oa,
                                       bsl::in_place,
                                       bsl::in_place,
                                       TEXT);
        ASSERT(&oa == mV.get_allocator().mechanism());
        ASSERT(&oa == mV->get_allocator().mechanism());
        ASSERT(&oa == (*mV)->get_allocator().mechanism());

        bsl::expected<int, Leading> mE(bsl::allocator_arg,
                                       &oa,
                                       bsl::unexpect,
                                       bsl::in_place,
                                       TEXT);
        ASSERT(&oa == mE.error().get_allocator().mechanism());

        bsl::expected<void, Leading> mW(bsl::allocator_arg,
                                        &oa,
                                        bsl::unexpect,
                                        bsl::in_place,
                                        TEXT);
        ASSERT(&oa == mW.error().get_allocator().mechanism());
        ASSERT(TEXT == *mW.error());
    }
    {
        bsl::expected<MoveLeading, int> mV(bsl::allocator_arg,
                                           &oa,
                                           bsl::in_place,
                                           bsl::in_place,
                                           7);
        bsl::expected<MoveLeading, int> v(std::move(mV));
        ASSERTV((*v)->data(), 7 == (*v)->data());
        ASSERT(&oa == v->get_allocator().mechanism());

        bsl::expected<void, MoveLeading> mW(bsl::allocator_arg,
                                            &oa,
                                            bsl::unexpect,
                                            bsl::in_place,
                                            9);
        bsl::expected<void, MoveLeading> w(std::move(mW));
        ASSERTV(w.error()->data(), 9 == w.error()->data());
        ASSERT(&oa == w.error().get_allocator().mechanism());
    }

    // An allocator-aware immovable payload.

    {
        typedef bsl::expected<AllocImmovable, int>  ValueObj;
        typedef bsl::expected<int, AllocImmovable>  ErrorObj;
        typedef bsl::expected<void, AllocImmovable> VoidObj;

        ValueObj mV(bsl::allocator_arg, &oa, bsl::in_place, 7);
        ASSERTV(mV->value(), 7 == mV->value());
        ASSERT(&oa == mV->get_allocator().mechanism());

        ErrorObj mE(bsl::allocator_arg, &oa, bsl::unexpect, 8);
        ASSERTV(mE.error().value(), 8 == mE.error().value());
        ASSERT(&oa == mE.error().get_allocator().mechanism());

        VoidObj mW(bsl::allocator_arg, &oa, bsl::unexpect, 9);
        ASSERTV(mW.error().value(), 9 == mW.error().value());
        ASSERT(&oa == mW.error().get_allocator().mechanism());
        mW.emplace();
        ASSERT(mW.has_value());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        ASSERT(!std::is_move_constructible<ValueObj>::value);
        ASSERT(!std::is_move_constructible<ErrorObj>::value);
        ASSERT(!std::is_move_constructible<VoidObj>::value);
#endif
    }

    // A non-allocator-aware move-only payload.

    {
        typedef bsl::expected<MoveOnlyError, int> ValueObj;
        typedef bsl::expected<int, MoveOnlyError> ErrorObj;

        ValueObj mV(bsl::in_place, 7);
        ValueObj mV2(std::move(mV));
        ASSERTV(mV2->value(), 7 == mV2->value());
        ValueObj mV3(bsl::unexpect, 8);
        mV3 = std::move(mV2);
        ASSERTV(mV3->value(), 7 == mV3->value());
        mV3.swap(mV2);
        ASSERTV(mV2->value(), 7 == mV2->value());

        ErrorObj mE(bsl::unexpect, 9);
        ErrorObj mE2(std::move(mE));
        ASSERTV(mE2.error().value(), 9 == mE2.error().value());
        ErrorObj mE3(0);
        mE3 = std::move(mE2);
        ASSERTV(mE3.error().value(), 9 == mE3.error().value());
        swap(mE3, mE2);
        ASSERTV(mE2.error().value(), 9 == mE2.error().value());
    }

    ASSERTV(oa.numBlocksInUse(), 0 == oa.numBlocksInUse());
}
#endif

                      // ==============================
                      // namespace AdlAsConst
                      // ==============================

namespace AdlAsConst {

/// An error type whose namespace declares its own `as_const`, which
/// argument-dependent lookup finds for any call with an `Error` argument.
struct Error {
    int d_value;

    explicit Error(int value) : d_value(value) {}
};

/// Return the specified `object`.
template <class t_TYPE>
const t_TYPE& as_const(t_TYPE& object)
{
    return object;
}

}  // close namespace AdlAsConst

/// Exercise `bsl::expected<VALUE, int>`, where the (template parameter)
/// `VALUE` is a cv-qualified `void`.
template <class VALUE>
void testCvVoidValueType()
{
    typedef bsl::expected<VALUE, int> Obj;

    Obj       mA;
    const Obj B(bsl::in_place);
    const Obj C(bsl::unexpect, 3);
    const Obj D(C);

    ASSERT(mA.has_value());
    ASSERT(B.has_value());
    B.value();
    *B;
    ASSERT(3 == D.error());
    ASSERT(C == D);
    mA = C;
    ASSERT(3 == mA.error());
    mA.emplace();
    ASSERT(mA.has_value());

    // Convert across value qualifications and error types, both ways, from
    // lvalues and rvalues, with and without an allocator.

    typedef bsl::expected<VALUE, short>             Short;
    typedef bsl::expected<void, int>                Plain;
    typedef bsl::expected<VALUE, const char *>      Text;
    typedef bsl::expected<void, bsl::string>        PlainString;
    typedef bsl::expected<const void, bsl::string>  ConstString;

    const Short sv;
    const Short se(bsl::unexpect, static_cast<short>(4));

    const Plain p1(sv);
    ASSERT(p1.has_value());
    const Plain p2(se);
    ASSERT(4 == p2.error());
    const Plain p3(Short(bsl::unexpect, static_cast<short>(5)));
    ASSERT(5 == p3.error());

    const Obj o1(Plain(bsl::unexpect, 6));
    ASSERT(6 == o1.error());
    const Obj o2(p2);
    ASSERT(4 == o2.error());

    bslma::TestAllocator ta("cv-void");

    const Text te(bsl::unexpect, "a string too long for the small buffer");

    const PlainString s1(bsl::allocator_arg, &ta, te);
    ASSERT(!s1.has_value());
    ASSERT(&ta == s1.get_allocator().mechanism());
    ASSERT("a string too long for the small buffer" == s1.error());

    const ConstString s2(bsl::allocator_arg, &ta, s1);
    ASSERT(&ta == s2.get_allocator().mechanism());
    ASSERT(s1.error() == s2.error());

    ConstString       mSource(s2);
    PlainString       mS3(bsl::allocator_arg, &ta, MoveUtil::move(mSource));
    ASSERT(&ta == mS3.get_allocator().mechanism());
    ASSERT(s1.error() == mS3.error());

    const ConstString s4(bsl::allocator_arg, &ta, Text());
    ASSERT(s4.has_value());
}

/// Return `true` if the specified `object` holds neither a value nor an error
/// -- a state a `bsl::expected` must never reach -- and `false` otherwise.
/// Note that `error()` on such an object reaches `bsl::get` on a valueless
/// `bsl::variant`, which throws.
template <class OBJ>
bool isValueless(const OBJ& object)
{
    if (object.has_value()) {
        return false;                                                 // RETURN
    }
    BSLS_TRY {
        (void)object.error();
    }
    BSLS_CATCH(const std::exception&) {
        return true;                                                  // RETURN
    }
    return false;
}

/// Return a `TYPE` that holds the specified `id`: `id` itself for `int`, and
/// its decimal digit as a one-character string for `bsl::string`.
template <class TYPE>
TYPE makeOther(int id);

template <>
int makeOther<int>(int id)
{
    return id;
}

template <>
bsl::string makeOther<bsl::string>(int id)
{
    return bsl::string(1, static_cast<char>('0' + id));
}

/// Drive each assignment that changes the state of `bsl::expected<bsl::string,
/// OTHER>` and `bsl::expected<OTHER, bsl::string>` from an object or argument
/// with a different allocator, failing the target's allocations one at a time.
/// Check that a failed assignment leaves the target in its prior state, and
/// never holding neither a value nor an error.  The (template parameter)
/// `OTHER` is `int` or `bsl::string`, so that the value, the error, or both
/// are allocator-aware.
template <class OTHER>
void testAssignmentUnderAllocationFailure()
{
    typedef bsl::expected<bsl::string, OTHER> ValueObj;
    typedef bsl::expected<OTHER, bsl::string> ErrorObj;

    const char *const LONG = "a string too long for the short-string buffer";
    const OTHER       OLD_ERROR = makeOther<OTHER>(1);
    const OTHER       OLD_VALUE = makeOther<OTHER>(2);

    enum { k_NUM_OPS = 8 };

    for (int op = 0; op < k_NUM_OPS; ++op) {
        const bool VALUE_OP = op < 4;  // error -> value, else the reverse

        for (int limit = 0; limit < 32; ++limit) {
            bslma::TestAllocator ta("target");
            bslma::TestAllocator sa("source");

            ValueObj mV(bsl::allocator_arg, &ta, bsl::unexpect, OLD_ERROR);
            ErrorObj mE(bsl::allocator_arg, &ta, OLD_VALUE);

            ValueObj    srcV(bsl::allocator_arg, &sa, LONG);
            ErrorObj    srcE(bsl::allocator_arg, &sa, bsl::unexpect, LONG);
            bsl::string value(LONG, &sa);
            bsl::unexpected<bsl::string> unex(bsl::allocator_arg, &sa, LONG);

            ta.setAllocationLimit(limit);
            bool done = false;
            BSLS_TRY {
                switch (op) {
                  case 0:  mV = srcV;                         break;
                  case 1:  mV = MoveUtil::move(srcV);         break;
                  case 2:  mV = value;                        break;
                  case 3:  mV = MoveUtil::move(value);        break;
                  case 4:  mE = srcE;                         break;
                  case 5:  mE = MoveUtil::move(srcE);         break;
                  case 6:  mE = unex;                         break;
                  default: mE = MoveUtil::move(unex);         break;
                }
                done = true;
            }
            BSLS_CATCH(const bslma::TestAllocatorException&) {
            }
            ta.setAllocationLimit(-1);

            if (VALUE_OP) {
                ASSERTV(op, limit, !isValueless(mV));
                if (isValueless(mV)) {
                    break;
                }
                if (done) {
                    ASSERTV(op, limit, mV.has_value());
                    ASSERTV(op, limit, LONG == *mV);
                    break;
                }
                ASSERTV(op, limit, !mV.has_value());
                ASSERTV(op, limit, OLD_ERROR == mV.error());
            }
            else {
                ASSERTV(op, limit, !isValueless(mE));
                if (isValueless(mE)) {
                    break;
                }
                if (done) {
                    ASSERTV(op, limit, !mE.has_value());
                    ASSERTV(op, limit, LONG == mE.error());
                    break;
                }
                ASSERTV(op, limit, mE.has_value());
                ASSERTV(op, limit, OLD_VALUE == *mE);
            }
        }
    }
}

/// Call `emplace` on `bsl::expected<bsl::string, OTHER>` objects holding an
/// error and holding a value, moving in a `bsl::string` that has a different
/// allocator, and fail the target's allocations one at a time.  Check that a
/// failed `emplace` leaves the object unchanged, and never holding neither a
/// value nor an error.  The (template parameter) `OTHER` is `int` or
/// `bsl::string`, so that the error is allocator-aware or not.
template <class OTHER>
void testEmplaceUnderAllocationFailure()
{
    typedef bsl::expected<bsl::string, OTHER> Obj;

    const char *const OLD = "the value this object held before emplace";
    const char *const NEW = "a string too long for the short-string buffer";
    const OTHER       OLD_ERROR = makeOther<OTHER>(1);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    const bool k_STRONG_FROM_ERROR = true;
#else
    // Below C++11, `emplace` on an object holding an error builds the value
    // in place when neither type's move is known not to throw, as is the case
    // for `bsl::string`; see {Pre-C++20 Differences}.
    const bool k_STRONG_FROM_ERROR =
                     bsl::is_nothrow_move_constructible<bsl::string>::value ||
                     bsl::is_nothrow_move_constructible<OTHER>::value;
#endif

    for (int fromValue = 0; fromValue < 2; ++fromValue) {
        if (!fromValue && !k_STRONG_FROM_ERROR) {
            continue;
        }
        for (int limit = 0; limit < 32; ++limit) {
            bslma::TestAllocator ta("target");
            bslma::TestAllocator sa("source");

            Obj mX(bsl::allocator_arg, &ta, bsl::unexpect, OLD_ERROR);
            if (fromValue) {
                mX = bsl::string(OLD);
            }
            bsl::string value(NEW, &sa);

            ta.setAllocationLimit(limit);
            bool done = false;
            BSLS_TRY {
                bsl::string& ref = mX.emplace(MoveUtil::move(value));
                ASSERTV(fromValue, limit, &ref == &*mX);
                done = true;
            }
            BSLS_CATCH(const bslma::TestAllocatorException&) {
            }
            ta.setAllocationLimit(-1);

            ASSERTV(fromValue, limit, !isValueless(mX));
            if (isValueless(mX)) {
                break;
            }
            if (done) {
                ASSERTV(fromValue, limit, mX.has_value());
                ASSERTV(fromValue, limit, NEW == *mX);
                ASSERTV(fromValue, limit, &ta == mX->get_allocator());
                break;
            }
            if (fromValue) {
                ASSERTV(fromValue, limit, mX.has_value());
                ASSERTV(fromValue, limit, OLD == *mX);
            }
            else {
                ASSERTV(fromValue, limit, !mX.has_value());
                ASSERTV(fromValue, limit, OLD_ERROR == mX.error());
            }
        }
    }
}

/// Return `true` if the type of the specified object is `t_TYPE`, and `false`
/// otherwise.
template <class t_TYPE, class t_OBJECT>
bool isSameType(const t_OBJECT&)
{
    return bsl::is_same<t_TYPE, t_OBJECT>::value;
}

/// Return a `bsl::expected<int, bsl::string>` holding the error described by
/// the specified `text`, whose contained `bsl::string` is constructed with
/// the specified `allocator`, via `bsl::make_unexpected_error`.  Used to
/// confirm that the allocator supplied to `bsl::make_unexpected_error` is the
/// one observed by the caller of a function that returns the resulting
/// `bsl::expected`.
bsl::expected<int, bsl::string> expectedViaMakeUnexpectedA(
                                              const bsl::string&  text,
                                              bslma::Allocator   *allocator)
{
    return bsl::make_unexpected_error<int>(bsl::allocator_arg,
                                           allocator,
                                           text);
}

// ============================================================================
//                    EXERCISE-ALL-OPERATIONS TEST APPARATUS
// ----------------------------------------------------------------------------

namespace {

                        // ===========================
                        // struct TestTypeCapabilities
                        // ===========================

/// The operations a `bsltf` test type might not support.
enum TestTypeCapability {
    e_DEFAULT_CONSTRUCTIBLE  = 1 << 0,
    e_CONSTRUCTIBLE_FROM_INT = 1 << 1,
    e_COPY_CONSTRUCTIBLE     = 1 << 2,
    e_MOVE_CONSTRUCTIBLE     = 1 << 3,
    e_COPY_ASSIGNABLE        = 1 << 4,
    e_MOVE_ASSIGNABLE        = 1 << 5,
    e_SWAPPABLE              = 1 << 6,
    e_EQUALITY_COMPARABLE    = 1 << 7
};

/// This class template provides, for each operation in `TestTypeCapability`,
/// a `bsl::integral_constant` that is `true` if a type supports it.  The
/// specified `t_LACKS` is the bitwise OR of the operations the type does not
/// support.
template <int t_LACKS>
struct TestTypeCapabilitiesImp {
    typedef bsl::integral_constant<bool, !(t_LACKS & e_DEFAULT_CONSTRUCTIBLE)>
                                                        DefaultConstructible;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_CONSTRUCTIBLE_FROM_INT)>
                                                        ConstructibleFromInt;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_COPY_CONSTRUCTIBLE)>
                                                        CopyConstructible;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_MOVE_CONSTRUCTIBLE)>
                                                        MoveConstructible;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_COPY_ASSIGNABLE)>
                                                        CopyAssignable;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_MOVE_ASSIGNABLE)>
                                                        MoveAssignable;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_SWAPPABLE)>
                                                        Swappable;
    typedef bsl::integral_constant<bool, !(t_LACKS & e_EQUALITY_COMPARABLE)>
                                                        EqualityComparable;
};

/// This traits class reports which operations the (template parameter)
/// `TYPE`, a `bsltf` test type, supports.  The primary template describes a
/// type that supports all of them; each specialization names what one of the
/// other types lacks.  This is spelled out rather than detected, because
/// C++03 cannot detect most of it; `checkTestTypeCapabilities` checks it
/// against the standard traits wherever those exist.
template <class TYPE>
struct TestTypeCapabilities : TestTypeCapabilitiesImp<0> {
};

template <>
struct TestTypeCapabilities<bsltf::AllocEmplacableTestType>
: TestTypeCapabilitiesImp<e_CONSTRUCTIBLE_FROM_INT> {
};

template <>
struct TestTypeCapabilities<bsltf::ConvertibleValueWrapper<int> >
: TestTypeCapabilitiesImp<e_DEFAULT_CONSTRUCTIBLE> {
};

template <>
struct TestTypeCapabilities<bsltf::CopyMoveTracker>
: TestTypeCapabilitiesImp<e_CONSTRUCTIBLE_FROM_INT> {
};

template <>
struct TestTypeCapabilities<bsltf::EmplacableTestType>
: TestTypeCapabilitiesImp<e_CONSTRUCTIBLE_FROM_INT> {
};

template <>
struct TestTypeCapabilities<bsltf::EnumeratedTestType::Enum>
: TestTypeCapabilitiesImp<e_CONSTRUCTIBLE_FROM_INT> {
};

template <>
struct TestTypeCapabilities<bsltf::MoveOnlyAllocTestType>
: TestTypeCapabilitiesImp<e_COPY_CONSTRUCTIBLE | e_COPY_ASSIGNABLE> {
};

template <>
struct TestTypeCapabilities<bsltf::NonAssignableTestType>
: TestTypeCapabilitiesImp<e_COPY_ASSIGNABLE | e_MOVE_ASSIGNABLE |
                          e_SWAPPABLE> {
};

template <>
struct TestTypeCapabilities<bsltf::NonCopyConstructibleTestType>
: TestTypeCapabilitiesImp<e_COPY_CONSTRUCTIBLE | e_MOVE_CONSTRUCTIBLE |
                          e_SWAPPABLE> {
};

template <>
struct TestTypeCapabilities<bsltf::NonDefaultConstructibleTestType>
: TestTypeCapabilitiesImp<e_DEFAULT_CONSTRUCTIBLE> {
};

template <>
struct TestTypeCapabilities<bsltf::NonEqualComparableTestType>
: TestTypeCapabilitiesImp<e_EQUALITY_COMPARABLE> {
};

template <>
struct TestTypeCapabilities<bsltf::NonOptionalAllocTestType>
: TestTypeCapabilitiesImp<e_DEFAULT_CONSTRUCTIBLE |
                          e_CONSTRUCTIBLE_FROM_INT> {
};

template <>
struct TestTypeCapabilities<bsltf::WellBehavedMoveOnlyAllocTestType>
: TestTypeCapabilitiesImp<e_COPY_CONSTRUCTIBLE | e_COPY_ASSIGNABLE> {
};

template <>
struct TestTypeCapabilities<bsl::string>
: TestTypeCapabilitiesImp<e_CONSTRUCTIBLE_FROM_INT> {
};

/// Check at compile time that `TestTypeCapabilities<TYPE>` agrees with the
/// standard traits for the (template parameter) `TYPE`, as far as the
/// language mode offers them.
template <class TYPE>
void checkTestTypeCapabilities()
{
    // Below C++11 there is nothing to check against, and `Caps` would be
    // unused.

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
    typedef TestTypeCapabilities<TYPE> Caps;

    BSLMF_ASSERT(Caps::DefaultConstructible::value ==
                                   std::is_default_constructible<TYPE>::value);
    BSLMF_ASSERT(Caps::ConstructibleFromInt::value ==
                                 (std::is_constructible<TYPE, int>::value));
    BSLMF_ASSERT(Caps::CopyConstructible::value ==
                                      std::is_copy_constructible<TYPE>::value);
    BSLMF_ASSERT(Caps::MoveConstructible::value ==
                                      std::is_move_constructible<TYPE>::value);
    BSLMF_ASSERT(Caps::CopyAssignable::value ==
                                         std::is_copy_assignable<TYPE>::value);
    BSLMF_ASSERT(Caps::MoveAssignable::value ==
                                         std::is_move_assignable<TYPE>::value);
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
    BSLMF_ASSERT(Caps::Swappable::value == std::is_swappable<TYPE>::value);
#endif
#ifdef BSLS_LIBRARYFEATURES_HAS_CPP20_CONCEPTS
    BSLMF_ASSERT(Caps::EqualityComparable::value ==
                                             std::equality_comparable<TYPE>);
#endif
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
}

                          // ========================
                          // bsltf value construction
                          // ========================

/// Create at the specified `address` an object of the (template parameter)
/// `TYPE` whose value is unique for the specified `identifier`, supplying the
/// specified `allocator` to it if `TYPE` is allocator-aware.
template <class TYPE>
void emplaceTestValue(TYPE             *address,
                      int               identifier,
                      bslma::Allocator *allocator)
{
    bsltf::TemplateTestFacility::emplace(address, identifier, allocator);
}

/// Create a `bsltf::CopyMoveTracker` at the specified `address`.  Note that
/// a `CopyMoveTracker` has no value -- every object equals every other -- so
/// the `identifier` is ignored, as is the `allocator`.
BSLA_MAYBE_UNUSED
void emplaceTestValue(bsltf::CopyMoveTracker *address,
                      int                     ,
                      bslma::Allocator       *)
{
    ::new (static_cast<void *>(address)) bsltf::CopyMoveTracker();
}

/// The text that begins every `bsl::string` made by `emplaceTestValue`.  It
/// is long enough that each string allocates.
const char k_STRING_PREFIX[] = "a string long enough to allocate memory: ";

/// Create at the specified `address` a `bsl::string` that holds
/// `k_STRING_PREFIX` followed by the decimal digits of the specified
/// `identifier`, using the specified `allocator`.
BSLA_MAYBE_UNUSED
void emplaceTestValue(bsl::string      *address,
                      int               identifier,
                      bslma::Allocator *allocator)
{
    char buffer[sizeof k_STRING_PREFIX + 16];
    snprintf(buffer, sizeof buffer, "%s%d", k_STRING_PREFIX, identifier);
    ::new (static_cast<void *>(address)) bsl::string(buffer, allocator);
}

/// Create at the specified `address` a `bsltf::EmplacableTestType` from its
/// first `identifier` constructor arguments, the first of which is
/// `identifier` itself, as `TemplateTestFacility::emplace` does; that is the
/// value `TemplateTestFacility::getIdentifier` maps back to `identifier`.
/// The behavior is undefined unless `0 <= identifier <= 4`.  Note that
/// `TemplateTestFacility::emplace` is not used: it passes each argument as a
/// `bslmf::MovableRef` to a by-value parameter, a conversion that Sun Studio
/// finds ambiguous in C++03.  Temporaries need no conversion.
BSLA_MAYBE_UNUSED
void emplaceTestValue(bsltf::EmplacableTestType *address,
                      int                        identifier,
                      bslma::Allocator          *)
{
    typedef bsltf::EmplacableTestType Type;

    void *raw = static_cast<void *>(address);
    switch (identifier) {
      case 0: {
        ::new (raw) Type();
      } break;
      case 1: {
        ::new (raw) Type(Type::ArgType01(1));
      } break;
      case 2: {
        ::new (raw) Type(Type::ArgType01(2), Type::ArgType02(20));
      } break;
      case 3: {
        ::new (raw) Type(Type::ArgType01( 3),
                         Type::ArgType02(20),
                         Type::ArgType03(23));
      } break;
      default: {
        BSLS_ASSERT_OPT(4 == identifier);
        ::new (raw) Type(Type::ArgType01( 4),
                         Type::ArgType02(20),
                         Type::ArgType03(23),
                         Type::ArgType04(44));
      } break;
    }
}

/// Create at the specified `address` a `bsltf::AllocEmplacableTestType` from
/// its first `identifier` constructor arguments, which is the value that
/// `TemplateTestFacility::getIdentifier` maps back to `identifier`, using the
/// specified `allocator`.  The behavior is undefined unless
/// `0 <= identifier <= 4`.  Note that `TemplateTestFacility::emplace` is not
/// used: its overload for this type does not compile given a
/// `bslma::Allocator *`, and it passes a first argument that `getIdentifier`
/// rejects for any `identifier` but 1.
BSLA_MAYBE_UNUSED
void emplaceTestValue(bsltf::AllocEmplacableTestType *address,
                      int                             identifier,
                      bslma::Allocator               *allocator)
{
    typedef bsltf::AllocEmplacableTestType Type;

    // Each argument is a temporary, which initializes the by-value parameter
    // directly.  A `bslmf::MovableRef` would need a conversion, which Sun
    // Studio finds ambiguous in C++03.

    void *raw = static_cast<void *>(address);
    switch (identifier) {
      case 0: {
        ::new (raw) Type(allocator);
      } break;
      case 1: {
        ::new (raw) Type(Type::ArgType01(1, allocator), allocator);
      } break;
      case 2: {
        ::new (raw) Type(Type::ArgType01( 1, allocator),
                         Type::ArgType02(20, allocator),
                         allocator);
      } break;
      case 3: {
        ::new (raw) Type(Type::ArgType01( 1, allocator),
                         Type::ArgType02(20, allocator),
                         Type::ArgType03(23, allocator),
                         allocator);
      } break;
      default: {
        BSLS_ASSERT_OPT(4 == identifier);
        ::new (raw) Type(Type::ArgType01( 1, allocator),
                         Type::ArgType02(20, allocator),
                         Type::ArgType03(23, allocator),
                         Type::ArgType04(44, allocator),
                         allocator);
      } break;
    }
}

/// Create at the specified `address` a `bsl::unexpected<TYPE>` holding the
/// value that `emplaceTestValue` creates for the specified `identifier`: moved
/// in from such a value, created with the specified `allocator`, if `TYPE`
/// is movable (`bsl::true_type`), and otherwise built in place from
/// `identifier`.
template <class TYPE>
void emplaceUnexpected(bsl::unexpected<TYPE> *address,
                       int                    identifier,
                       bslma::Allocator      *allocator,
                       bsl::true_type)
{
    bsls::ObjectBuffer<TYPE> value;
    emplaceTestValue(value.address(), identifier, allocator);
    bslma::DestructorGuard<TYPE> guard(value.address());

    ::new (static_cast<void *>(address))
                  bsl::unexpected<TYPE>(bsl::in_place,
                                        MoveUtil::move(value.object()));
}

template <class TYPE>
void emplaceUnexpected(bsl::unexpected<TYPE> *address,
                       int                    identifier,
                       bslma::Allocator      *,
                       bsl::false_type)
{
    ::new (static_cast<void *>(address))
                              bsl::unexpected<TYPE>(bsl::in_place, identifier);
}

/// Create at the specified `address` a `bsl::unexpected<TYPE>` holding the
/// value identified by the specified `identifier`; see `emplaceUnexpected`,
/// to which the specified `allocator` is passed.
template <class TYPE>
void emplaceTestValue(bsl::unexpected<TYPE> *address,
                      int                    identifier,
                      bslma::Allocator      *allocator)
{
    emplaceUnexpected(
                  address,
                  identifier,
                  allocator,
                  typename TestTypeCapabilities<TYPE>::MoveConstructible());
}

/// Create at the specified `address` a `bsl::expected<VALUE, ERROR>` in the
/// value state, holding the value that `emplaceTestValue` creates for the
/// specified `identifier`: moved in from such a value, created with the
/// specified `allocator`, if `VALUE` is movable (`bsl::true_type`), and
/// otherwise built in place from `identifier`.
template <class VALUE, class ERROR>
void emplaceValueState(bsl::expected<VALUE, ERROR> *address,
                       int                          identifier,
                       bslma::Allocator            *allocator,
                       bsl::true_type)
{
    bsls::ObjectBuffer<VALUE> value;
    emplaceTestValue(value.address(), identifier, allocator);
    bslma::DestructorGuard<VALUE> guard(value.address());

    ::new (static_cast<void *>(address))
            bsl::expected<VALUE, ERROR>(bsl::in_place,
                                        MoveUtil::move(value.object()));
}

template <class VALUE, class ERROR>
void emplaceValueState(bsl::expected<VALUE, ERROR> *address,
                       int                          identifier,
                       bslma::Allocator            *,
                       bsl::false_type)
{
    ::new (static_cast<void *>(address))
                 bsl::expected<VALUE, ERROR>(bsl::in_place, identifier);
}

/// Create at the specified `address` a `bsl::expected<void, ERROR>` in the
/// value state.  The identifier and allocator are ignored.
template <class ERROR>
void emplaceValueState(bsl::expected<void, ERROR> *address,
                       int                         ,
                       bslma::Allocator           *,
                       bsl::true_type)
{
    ::new (static_cast<void *>(address)) bsl::expected<void, ERROR>();
}

/// Create at the specified `address` a `bsl::expected<VALUE, ERROR>` in the
/// error state, holding the error that `emplaceTestValue` creates for the
/// specified `identifier`: moved in from such an error, created with the
/// specified `allocator`, if `ERROR` is movable (`bsl::true_type`), and
/// otherwise built in place from `identifier`.
template <class VALUE, class ERROR>
void emplaceErrorState(bsl::expected<VALUE, ERROR> *address,
                       int                          identifier,
                       bslma::Allocator            *allocator,
                       bsl::true_type)
{
    bsls::ObjectBuffer<ERROR> error;
    emplaceTestValue(error.address(), identifier, allocator);
    bslma::DestructorGuard<ERROR> guard(error.address());

    ::new (static_cast<void *>(address))
            bsl::expected<VALUE, ERROR>(bsl::unexpect,
                                        MoveUtil::move(error.object()));
}

template <class VALUE, class ERROR>
void emplaceErrorState(bsl::expected<VALUE, ERROR> *address,
                       int                          identifier,
                       bslma::Allocator            *,
                       bsl::false_type)
{
    ::new (static_cast<void *>(address))
                 bsl::expected<VALUE, ERROR>(bsl::unexpect, identifier);
}

/// This traits class is `bsl::true_type` if the (template parameter) `TYPE`
/// is `void` or is movable, and `bsl::false_type` otherwise.
template <class TYPE>
struct IsVoidOrMovable : TestTypeCapabilities<TYPE>::MoveConstructible {
};

template <>
struct IsVoidOrMovable<void> : bsl::true_type {
};

/// Create at the specified `address` a `bsl::expected<VALUE, ERROR>`: in
/// the value state if the specified `identifier` is not negative, holding the
/// value that `emplaceTestValue` creates for `identifier` (if `VALUE` is not
/// `void`), and otherwise in the error state, holding the error it creates
/// for `-identifier`.  The value or error is created with the specified
/// `allocator` and moved in if its type is movable; the `expected` object
/// itself uses the default allocator, so any two objects this creates can be
/// swapped or assigned.
template <class VALUE, class ERROR>
void emplaceTestValue(bsl::expected<VALUE, ERROR> *address,
                      int                          identifier,
                      bslma::Allocator            *allocator)
{
    if (0 <= identifier) {
        emplaceValueState(address,
                          identifier,
                          allocator,
                          typename IsVoidOrMovable<VALUE>::type());
    }
    else {
        emplaceErrorState(
                    address,
                    -identifier,
                    allocator,
                    typename TestTypeCapabilities<ERROR>::MoveConstructible());
    }
}

/// Return the identifier of the value of the specified `object`, which must
/// have been created by `emplaceTestValue` or be a copy of such an object.
template <class TYPE>
int testValueId(const TYPE& object)
{
    return bsltf::TemplateTestFacility::getIdentifier(object);
}

/// Return 0.  A `bsltf::CopyMoveTracker` has no value, so every object has
/// the same identifier.
BSLA_MAYBE_UNUSED
int testValueId(const bsltf::CopyMoveTracker&)
{
    return 0;
}

/// Return the identifier of the specified `object`, a `bsl::string` made by
/// `emplaceTestValue`, or -1 if `object` is not such a string.
BSLA_MAYBE_UNUSED
int testValueId(const bsl::string& object)
{
    const bsl::string::size_type k_LENGTH = sizeof k_STRING_PREFIX - 1;

    if (object.size() <= k_LENGTH
     || 0 != object.compare(0, k_LENGTH, k_STRING_PREFIX)) {
        return -1;                                                    // RETURN
    }
    return atoi(object.c_str() + k_LENGTH);
}

/// Return the identifier of the error held by the specified `object`.
template <class TYPE>
int testValueId(const bsl::unexpected<TYPE>& object)
{
    return testValueId(object.error());
}

                           // =====================
                           // class TestValueHolder
                           // =====================

/// This class template owns one object of the (template parameter) `TYPE`,
/// created by `emplaceTestValue`, and destroys it on destruction.  It lets a
/// test create a value of any `bsltf` type, even one that can be neither
/// copied nor moved, and pass it on by reference.
template <class TYPE>
class TestValueHolder {

    // DATA
    bsls::ObjectBuffer<TYPE> d_buffer;

  private:
    // NOT IMPLEMENTED
    TestValueHolder(const TestValueHolder&);
    TestValueHolder& operator=(const TestValueHolder&);

  public:
    // CREATORS

    /// Create an object of `TYPE` whose value is unique for the specified
    /// `identifier`, supplying the specified `allocator` to it if `TYPE` is
    /// allocator-aware.
    TestValueHolder(int identifier, bslma::Allocator *allocator)
    {
        emplaceTestValue(d_buffer.address(), identifier, allocator);
    }

    /// Destroy the held object.
    ~TestValueHolder() { bslma::DestructionUtil::destroy(d_buffer.address()); }

    // MANIPULATORS

    /// Return a reference providing modifiable access to the held object.
    TYPE& object() { return d_buffer.object(); }
};

/// Identifiers that `TestValueHolder<bsl::expected<V, E> >` maps to the value
/// or the error state; see `emplaceTestValue`.
enum {
    k_VALUE1 =  1,
    k_VALUE2 =  2,
    k_ERROR1 = -3,
    k_ERROR2 = -4
};

                            // ====================
                            // struct ObservedState
                            // ====================

/// This attribute type records the state of a
/// `bsl::expected` object -- whether it holds a value, and the identifier of
/// what it holds -- so that a test can check that an operation left another
/// object in the same state.
struct ObservedState {
    bool d_hasValue;  // `true` if the object holds a value
    int  d_id;        // identifier of the value or error; 0 for a `void` value
};

/// Return the identifier of the value held by the specified `object`.
template <class VALUE, class ERROR>
int valueId(const bsl::expected<VALUE, ERROR>& object)
{
    return testValueId(*object);
}

/// Return 0: a `bsl::expected<void, ERROR>` holds no value to identify.
template <class ERROR>
int valueId(const bsl::expected<void, ERROR>&)
{
    return 0;
}

/// Return the state of the specified `object`.
template <class VALUE, class ERROR>
ObservedState observe(const bsl::expected<VALUE, ERROR>& object)
{
    ObservedState result;
    result.d_hasValue = object.has_value();
    result.d_id       = object.has_value() ? valueId(object)
                                           : testValueId(object.error());
    return result;
}

/// Return `true` if the specified `object` is in the specified `state`, and
/// `false` otherwise.
template <class VALUE, class ERROR>
bool matches(const bsl::expected<VALUE, ERROR>& object,
             const ObservedState&               state)
{
    const ObservedState actual = observe(object);
    return actual.d_hasValue == state.d_hasValue && actual.d_id == state.d_id;
}

/// Return `true` if the specified `lhs` and `rhs` are the same state.
BSLA_MAYBE_UNUSED
bool sameState(const ObservedState& lhs, const ObservedState& rhs)
{
    return lhs.d_hasValue == rhs.d_hasValue && lhs.d_id == rhs.d_id;
}

/// Return `true` if the specified `object` holds a value whose identifier is
/// the specified `id` (any value, if `VALUE` is `void`, in which case `id`
/// must be 0), and `false` otherwise.
template <class VALUE, class ERROR>
bool holdsValue(const bsl::expected<VALUE, ERROR>& object, int id)
{
    return object.has_value() && id == valueId(object);
}

/// Return `true` if the specified `object` holds an error whose identifier is
/// the specified `id`, and `false` otherwise.
template <class VALUE, class ERROR>
bool holdsError(const bsl::expected<VALUE, ERROR>& object, int id)
{
    return !object.has_value() && id == testValueId(object.error());
}

                         // =========================
                         // monadic identity functors
                         // =========================

// Each functor below returns what its argument came from, unchanged: a copy
// of an lvalue or `const` argument, and a non-`const` rvalue argument moved.
// Each returns exactly the type that the monadic operation it serves requires
// before C++17, which is also a type the operation accepts from C++17 on, so
// the same calls work in every language mode.  Each takes the `expected`
// type as its template parameter.

/// For `and_then` on an `expected` with a non-`void` value: return an
/// `expected` holding the value.
template <class OBJ>
struct AndThenIdentity {
    typedef typename OBJ::value_type Value;

    OBJ operator()(Value& value) const { return OBJ(bsl::in_place, value); }
    OBJ operator()(const Value& value) const
    {
        return OBJ(bsl::in_place, value);
    }
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    OBJ operator()(Value&& value) const
    {
        return OBJ(bsl::in_place, std::move(value));
    }
    OBJ operator()(const Value&& value) const
    {
        return OBJ(bsl::in_place, value);
    }
#endif
};

/// For `and_then` on an `expected<void, E>`: return an `expected` in the
/// value state.
template <class OBJ>
struct VoidAndThenIdentity {
    OBJ operator()() const { return OBJ(); }
};

/// For `or_else`: return an `expected` holding the error.
template <class OBJ>
struct OrElseIdentity {
    typedef typename OBJ::error_type Error;

    OBJ operator()(Error& error) const { return OBJ(bsl::unexpect, error); }
    OBJ operator()(const Error& error) const
    {
        return OBJ(bsl::unexpect, error);
    }
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    OBJ operator()(Error&& error) const
    {
        return OBJ(bsl::unexpect, std::move(error));
    }
    OBJ operator()(const Error&& error) const
    {
        return OBJ(bsl::unexpect, error);
    }
#endif
};

/// For `transform` on an `expected` with a non-`void` value: return the
/// value.
template <class OBJ>
struct TransformIdentity {
    typedef typename OBJ::value_type Value;

    Value operator()(Value& value) const { return value; }
    Value operator()(const Value& value) const { return value; }
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    Value operator()(Value&& value) const { return std::move(value); }
    Value operator()(const Value&& value) const { return value; }
#endif
};

/// For `transform` on an `expected<void, E>`: return nothing.
template <class OBJ>
struct VoidTransformIdentity {
    void operator()() const {}
};

/// For `transform_error`: return the error.
template <class OBJ>
struct TransformErrorIdentity {
    typedef typename OBJ::error_type Error;

    Error operator()(Error& error) const { return error; }
    Error operator()(const Error& error) const { return error; }
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    Error operator()(Error&& error) const { return std::move(error); }
    Error operator()(const Error&& error) const { return error; }
#endif
};

                 // =========================================
                 // exerciseAllOperations<A, B>, shared parts
                 // =========================================

// Each function below exercises one group of the members of the (template
// parameter) `OBJ`, a specialization of `bsl::expected` whose value type may
// or may not be `void`, and checks that every object it creates or modifies
// ends in the state it should; the specified `name` identifies `OBJ` in any
// failure.  Each takes a trailing `bsl::integral_constant` saying whether
// `OBJ` supports what the group needs, and its `bsl::false_type` overload does
// nothing.  The allocator-extended constructors are exercised only for an
// allocator-aware `OBJ`, with the specified `oa`, and check that the object
// uses it.  Every `expected` object that is copied, moved, assigned, or
// swapped comes from a `TestValueHolder`, so any two of them have the same
// allocator.

/// Return the allocator-awareness of the (template parameter) `OBJ`, as a
/// `bsl::integral_constant`.
template <class OBJ>
typename bslma::UsesBslmaAllocator<OBJ>::type isAllocatorAware()
{
    return typename bslma::UsesBslmaAllocator<OBJ>::type();
}

/// Exercise the allocator-extended constructors that copy the specified
/// `error` or `unexpected`.
template <class OBJ>
void exerciseAllocatorErrorCopyConstruction(
                 const char                                            *name,
                 const typename OBJ::error_type&                        error,
                 const bsl::unexpected<typename OBJ::error_type>&       unex,
                 bslma::TestAllocator                                  *oa,
                 bsl::true_type)
{
    const int EID = testValueId(error);
    const int UID = testValueId(unex);

    const OBJ A(bsl::allocator_arg, oa, bsl::unexpect, error);
    const OBJ B(bsl::allocator_arg, oa, unex);

    ASSERTV(name, holdsError(A, EID));
    ASSERTV(name, holdsError(B, UID));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorErrorCopyConstruction(
                             const char *,
                             const typename OBJ::error_type&,
                             const bsl::unexpected<typename OBJ::error_type>&,
                             bslma::TestAllocator *,
                             bsl::false_type)
{
}

/// Exercise the constructors that copy an error or an `unexpected`.
template <class OBJ>
void exerciseErrorCopyConstruction(const char           *name,
                                   bslma::TestAllocator *oa,
                                   bsl::true_type)
{
    typedef typename OBJ::error_type Error;
    typedef bsl::unexpected<Error>   Unexpected;

    TestValueHolder<Error>      error(3, oa);
    TestValueHolder<Unexpected> unex(4, oa);
    const Error&                E   = error.object();
    const Unexpected&           U   = unex.object();

    const OBJ A(bsl::unexpect, E);
    const OBJ B(U);

    ASSERTV(name, holdsError(A, testValueId(E)));
    ASSERTV(name, holdsError(B, testValueId(U)));

    exerciseAllocatorErrorCopyConstruction<OBJ>(name,
                                                E,
                                                U,
                                                oa,
                                                isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseErrorCopyConstruction(const char *,
                                   bslma::TestAllocator *,
                                   bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that move an error or an
/// `unexpected`.
template <class OBJ>
void exerciseAllocatorErrorMoveConstruction(const char           *name,
                                            bslma::TestAllocator *oa,
                                            bsl::true_type)
{
    typedef typename OBJ::error_type Error;
    typedef bsl::unexpected<Error>   Unexpected;

    TestValueHolder<Error>      error(3, oa);
    TestValueHolder<Unexpected> unex(4, oa);
    const int                   EID = testValueId(error.object());
    const int                   UID = testValueId(unex.object());

    const OBJ A(bsl::allocator_arg,
                oa,
                bsl::unexpect,
                MoveUtil::move(error.object()));
    const OBJ B(bsl::allocator_arg, oa, MoveUtil::move(unex.object()));

    ASSERTV(name, holdsError(A, EID));
    ASSERTV(name, holdsError(B, UID));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorErrorMoveConstruction(const char *,
                                            bslma::TestAllocator *,
                                            bsl::false_type)
{
}

/// Exercise the constructors that move an error or an `unexpected`.
template <class OBJ>
void exerciseErrorMoveConstruction(const char           *name,
                                   bslma::TestAllocator *oa,
                                   bsl::true_type)
{
    typedef typename OBJ::error_type Error;
    typedef bsl::unexpected<Error>   Unexpected;

    TestValueHolder<Error>      error(3, oa);
    TestValueHolder<Unexpected> unex(4, oa);
    const int                   EID = testValueId(error.object());
    const int                   UID = testValueId(unex.object());

    const OBJ A(bsl::unexpect, MoveUtil::move(error.object()));
    const OBJ B(MoveUtil::move(unex.object()));

    ASSERTV(name, holdsError(A, EID));
    ASSERTV(name, holdsError(B, UID));

    exerciseAllocatorErrorMoveConstruction<OBJ>(name,
                                                oa,
                                                isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseErrorMoveConstruction(const char *,
                                   bslma::TestAllocator *,
                                   bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that build the error from
/// an `int`.
template <class OBJ>
void exerciseAllocatorErrorIntConstruction(const char           *name,
                                           bslma::TestAllocator *oa,
                                           bsl::true_type)
{
    const bsl::unexpected<int> U6(6);
    bsl::unexpected<int>       u7(7);

    const OBJ A(bsl::allocator_arg, oa, bsl::unexpect, 5);
    const OBJ B(bsl::allocator_arg, oa, U6);
    const OBJ C(bsl::allocator_arg, oa, MoveUtil::move(u7));

    ASSERTV(name, holdsError(A, 5));
    ASSERTV(name, holdsError(B, 6));
    ASSERTV(name, holdsError(C, 7));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
    ASSERTV(name, oa == C.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorErrorIntConstruction(const char *,
                                           bslma::TestAllocator *,
                                           bsl::false_type)
{
}

/// Exercise the constructors that build the error from an `int`, including
/// the ones converting from a `bsl::unexpected<int>`.
template <class OBJ>
void exerciseErrorIntConstruction(const char           *name,
                                  bslma::TestAllocator *oa,
                                  bsl::true_type)
{
    const bsl::unexpected<int> U2(2);
    bsl::unexpected<int>       u3(3);

    const OBJ A(bsl::unexpect, 1);
    const OBJ B(U2);
    const OBJ C(MoveUtil::move(u3));

    ASSERTV(name, holdsError(A, 1));
    ASSERTV(name, holdsError(B, 2));
    ASSERTV(name, holdsError(C, 3));

    exerciseAllocatorErrorIntConstruction<OBJ>(name,
                                               oa,
                                               isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseErrorIntConstruction(const char *,
                                  bslma::TestAllocator *,
                                  bsl::false_type)
{
}

/// Exercise the allocator-extended constructor that value-initializes the
/// error.
template <class OBJ>
void exerciseAllocatorErrorDefaultConstruction(const char           *name,
                                               bslma::TestAllocator *oa,
                                               bsl::true_type)
{
    const OBJ A(bsl::allocator_arg, oa, bsl::unexpect);

    ASSERTV(name, !A.has_value());
    ASSERTV(name, oa == A.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorErrorDefaultConstruction(const char *,
                                               bslma::TestAllocator *,
                                               bsl::false_type)
{
}

/// Exercise the constructor that value-initializes the error.
template <class OBJ>
void exerciseErrorDefaultConstruction(const char           *name,
                                      bslma::TestAllocator *oa,
                                      bsl::true_type)
{
    const OBJ A(bsl::unexpect);

    ASSERTV(name, !A.has_value());

    exerciseAllocatorErrorDefaultConstruction<OBJ>(name,
                                                   oa,
                                                   isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseErrorDefaultConstruction(const char *,
                                      bslma::TestAllocator *,
                                      bsl::false_type)
{
}

/// Exercise the allocator-extended copy constructor.
template <class OBJ>
void exerciseAllocatorCopyConstruction(const char           *name,
                                       bslma::TestAllocator *oa,
                                       bsl::true_type)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    const OBJ&           V = value.object();
    const OBJ&           E = error.object();

    const OBJ A(bsl::allocator_arg, oa, V);
    const OBJ B(bsl::allocator_arg, oa, E);

    ASSERTV(name, matches(A, observe(V)));
    ASSERTV(name, matches(B, observe(E)));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorCopyConstruction(const char *,
                                       bslma::TestAllocator *,
                                       bsl::false_type)
{
}

/// Exercise the copy constructor.
template <class OBJ>
void exerciseCopyConstruction(const char           *name,
                              bslma::TestAllocator *oa,
                              bsl::true_type)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    const OBJ&           V = value.object();
    const OBJ&           E = error.object();

    const OBJ A(V);
    const OBJ B(E);

    ASSERTV(name, matches(A, observe(V)));
    ASSERTV(name, matches(B, observe(E)));

    exerciseAllocatorCopyConstruction<OBJ>(name, oa, isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseCopyConstruction(const char *,
                              bslma::TestAllocator *,
                              bsl::false_type)
{
}

/// Exercise the allocator-extended move constructor.
template <class OBJ>
void exerciseAllocatorMoveConstruction(const char           *name,
                                       bslma::TestAllocator *oa,
                                       bsl::true_type)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    const ObservedState  VS = observe(value.object());
    const ObservedState  ES = observe(error.object());

    const OBJ A(bsl::allocator_arg, oa, MoveUtil::move(value.object()));
    const OBJ B(bsl::allocator_arg, oa, MoveUtil::move(error.object()));

    ASSERTV(name, matches(A, VS));
    ASSERTV(name, matches(B, ES));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorMoveConstruction(const char *,
                                       bslma::TestAllocator *,
                                       bsl::false_type)
{
}

/// Exercise the move constructor.
template <class OBJ>
void exerciseMoveConstruction(const char           *name,
                              bslma::TestAllocator *oa,
                              bsl::true_type)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    const ObservedState  VS = observe(value.object());
    const ObservedState  ES = observe(error.object());

    const OBJ A(MoveUtil::move(value.object()));
    const OBJ B(MoveUtil::move(error.object()));

    ASSERTV(name, matches(A, VS));
    ASSERTV(name, matches(B, ES));

    exerciseAllocatorMoveConstruction<OBJ>(name, oa, isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseMoveConstruction(const char *,
                              bslma::TestAllocator *,
                              bsl::false_type)
{
}

/// The identifiers of the targets and sources of the assignment and `swap`
/// tests: a value and an error of each, so every pairing of states is tried.
BSLA_MAYBE_UNUSED
const int k_TARGET_IDS[] = { k_VALUE1, k_ERROR1 };
BSLA_MAYBE_UNUSED
const int k_SOURCE_IDS[] = { k_VALUE2, k_ERROR2 };
const int k_NUM_STATES   = 2;

/// Exercise the copy-assignment operator, from and to each state.
template <class OBJ>
void exerciseCopyAssignment(const char           *name,
                            bslma::TestAllocator *oa,
                            bsl::true_type)
{
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        for (int si = 0; si < k_NUM_STATES; ++si) {
            TestValueHolder<OBJ> target(k_TARGET_IDS[ti], oa);
            TestValueHolder<OBJ> source(k_SOURCE_IDS[si], oa);
            OBJ&                 mX = target.object();
            const OBJ&           Y  = source.object();

            OBJ& result = (mX = Y);

            ASSERTV(name, ti, si, &mX == &result);
            ASSERTV(name, ti, si, matches(mX, observe(Y)));
        }
    }
}

template <class OBJ>
void exerciseCopyAssignment(const char *,
                            bslma::TestAllocator *,
                            bsl::false_type)
{
}

/// Exercise the move-assignment operator, from and to each state.
template <class OBJ>
void exerciseMoveAssignment(const char           *name,
                            bslma::TestAllocator *oa,
                            bsl::true_type)
{
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        for (int si = 0; si < k_NUM_STATES; ++si) {
            TestValueHolder<OBJ> target(k_TARGET_IDS[ti], oa);
            TestValueHolder<OBJ> source(k_SOURCE_IDS[si], oa);
            OBJ&                 mX = target.object();
            const ObservedState  YS = observe(source.object());

            OBJ& result = (mX = MoveUtil::move(source.object()));

            ASSERTV(name, ti, si, &mX == &result);
            ASSERTV(name, ti, si, matches(mX, YS));
        }
    }
}

template <class OBJ>
void exerciseMoveAssignment(const char *,
                            bslma::TestAllocator *,
                            bsl::false_type)
{
}

/// Exercise assignment from a `const bsl::unexpected`, to each state.
template <class OBJ>
void exerciseErrorCopyAssignment(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    typedef bsl::unexpected<typename OBJ::error_type> Unexpected;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>        target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Unexpected> unex(4, oa);
        OBJ&                        mX = target.object();
        const Unexpected&           U  = unex.object();

        OBJ& result = (mX = U);

        ASSERTV(name, ti, &mX == &result);
        ASSERTV(name, ti, holdsError(mX, testValueId(U)));
    }
}

template <class OBJ>
void exerciseErrorCopyAssignment(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise assignment from a `bsl::unexpected` rvalue, to each state.
template <class OBJ>
void exerciseErrorMoveAssignment(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    typedef bsl::unexpected<typename OBJ::error_type> Unexpected;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>        target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Unexpected> unex(4, oa);
        OBJ&                        mX  = target.object();
        const int                   UID = testValueId(unex.object());

        OBJ& result = (mX = MoveUtil::move(unex.object()));

        ASSERTV(name, ti, &mX == &result);
        ASSERTV(name, ti, holdsError(mX, UID));
    }
}

template <class OBJ>
void exerciseErrorMoveAssignment(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise the member and free `swap` functions, for each pair of states.
template <class OBJ>
void exerciseSwap(const char *name, bslma::TestAllocator *oa, bsl::true_type)
{
    for (int ai = 0; ai < k_NUM_STATES; ++ai) {
        for (int bi = 0; bi < k_NUM_STATES; ++bi) {
            TestValueHolder<OBJ> a(k_TARGET_IDS[ai], oa);
            TestValueHolder<OBJ> b(k_SOURCE_IDS[bi], oa);
            OBJ&                 mA = a.object();
            OBJ&                 mB = b.object();
            const ObservedState  AS = observe(mA);
            const ObservedState  BS = observe(mB);

            mA.swap(mB);
            ASSERTV(name, ai, bi, matches(mA, BS));
            ASSERTV(name, ai, bi, matches(mB, AS));

            swap(mA, mB);
            ASSERTV(name, ai, bi, matches(mA, AS));
            ASSERTV(name, ai, bi, matches(mB, BS));
        }
    }
}

template <class OBJ>
void exerciseSwap(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise `has_value`, `operator bool`, and the `error` accessors, which
/// every `OBJ` supports.
template <class OBJ>
void exerciseErrorObservers(const char *name, bslma::TestAllocator *oa)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    const OBJ&           V   = value.object();
    OBJ&                 mE  = error.object();
    const OBJ&           E   = mE;
    const int            EID = testValueId(E.error());

    ASSERTV(name,  V.has_value());
    ASSERTV(name, !E.has_value());
    ASSERTV(name,  static_cast<bool>(V));
    ASSERTV(name, !static_cast<bool>(E));

    ASSERTV(name, EID == testValueId(mE.error()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    ASSERTV(name, EID == testValueId(std::move(mE).error()));
    ASSERTV(name, EID == testValueId(std::move(E).error()));
#endif
}

/// Exercise `error_or` on an lvalue object, in each state.
template <class OBJ>
void exerciseErrorOrLvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
    typedef typename OBJ::error_type Error;

    TestValueHolder<OBJ>   value(k_VALUE1, oa);
    TestValueHolder<OBJ>   error(k_ERROR1, oa);
    TestValueHolder<Error> other(4, oa);
    const OBJ&             V   = value.object();
    const OBJ&             E   = error.object();
    const Error&           O   = other.object();
    const int              EID = testValueId(E.error());
    const int              OID = testValueId(O);

    ASSERTV(name, OID == testValueId(V.error_or(O)));
    ASSERTV(name, EID == testValueId(E.error_or(O)));
}

template <class OBJ>
void exerciseErrorOrLvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// Exercise `error_or` on an rvalue object, in each state.
template <class OBJ>
void exerciseErrorOrRvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    typedef typename OBJ::error_type Error;

    TestValueHolder<OBJ>   value(k_VALUE1, oa);
    TestValueHolder<OBJ>   error(k_ERROR1, oa);
    TestValueHolder<Error> other1(3, oa);
    TestValueHolder<Error> other2(4, oa);
    const int              EID = testValueId(error.object().error());
    const int              OID = testValueId(other1.object());

    ASSERTV(name, OID == testValueId(std::move(value.object()).error_or(
                                             std::move(other1.object()))));
    ASSERTV(name, EID == testValueId(std::move(error.object()).error_or(
                                             std::move(other2.object()))));
#else
    (void)name;
    (void)oa;
#endif
}

template <class OBJ>
void exerciseErrorOrRvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// The identifiers of the objects compared by the equality tests: two values
/// and two errors, so every pairing of states is tried.
BSLA_MAYBE_UNUSED
const int k_COMPARED_IDS[] = { k_VALUE1, k_VALUE2, k_ERROR1, k_ERROR2 };
const int k_NUM_COMPARED   = 4;

/// Exercise the operators that compare two `expected` objects.
template <class OBJ>
void exerciseExpectedEquality(const char           *name,
                              bslma::TestAllocator *oa,
                              bsl::true_type)
{
    for (int i = 0; i < k_NUM_COMPARED; ++i) {
        for (int j = 0; j < k_NUM_COMPARED; ++j) {
            TestValueHolder<OBJ> x(k_COMPARED_IDS[i], oa);
            TestValueHolder<OBJ> y(k_COMPARED_IDS[j], oa);
            const OBJ&           X = x.object();
            const OBJ&           Y = y.object();

            // Two `CopyMoveTracker` objects always compare equal, and have
            // equal identifiers too.
            const bool EQUAL = sameState(observe(X), observe(Y));

            ASSERTV(name, i, j, EQUAL == (X == Y));
            ASSERTV(name, i, j, EQUAL == !(X != Y));
        }
    }
}

template <class OBJ>
void exerciseExpectedEquality(const char *,
                              bslma::TestAllocator *,
                              bsl::false_type)
{
}

/// Exercise the operators that compare an `expected` with an `unexpected`.
template <class OBJ>
void exerciseErrorEquality(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
    typedef bsl::unexpected<typename OBJ::error_type> Unexpected;

    for (int i = 0; i < k_NUM_STATES; ++i) {
        for (int j = 3; j <= 4; ++j) {
            TestValueHolder<OBJ>        x(k_TARGET_IDS[i], oa);
            TestValueHolder<Unexpected> u(j, oa);
            const OBJ&                  X = x.object();
            const Unexpected&           U = u.object();

            const bool EQUAL = holdsError(X, testValueId(U));

            ASSERTV(name, i, j, EQUAL == (X == U));
            ASSERTV(name, i, j, EQUAL == (U == X));
            ASSERTV(name, i, j, EQUAL == !(X != U));
            ASSERTV(name, i, j, EQUAL == !(U != X));
        }
    }
}

template <class OBJ>
void exerciseErrorEquality(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

               // ==============================================
               // exerciseAllOperations<A, B>, non-`void` values
               // ==============================================

// Each function below exercises a group of members that exists only when the
// value type of the (template parameter) `OBJ` is not `void`, in the manner
// described for the shared parts above.

/// Exercise the allocator-extended constructors that value-initialize the
/// value.
template <class OBJ>
void exerciseAllocatorDefaultConstruction(const char           *name,
                                          bslma::TestAllocator *oa,
                                          bsl::true_type)
{
    const OBJ A(bsl::allocator_arg, oa);
    const OBJ B(bsl::allocator_arg, oa, bsl::in_place);

    ASSERTV(name, A.has_value());
    ASSERTV(name, B.has_value());
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorDefaultConstruction(const char *,
                                          bslma::TestAllocator *,
                                          bsl::false_type)
{
}

/// Exercise the constructors that value-initialize the value.
template <class OBJ>
void exerciseDefaultConstruction(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    OBJ       mA;
    const OBJ B(bsl::in_place);

    ASSERTV(name, mA.has_value());
    ASSERTV(name, B.has_value());

    exerciseAllocatorDefaultConstruction<OBJ>(name,
                                              oa,
                                              isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseDefaultConstruction(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that copy the specified
/// `value`.
template <class OBJ>
void exerciseAllocatorValueCopyConstruction(
                                   const char                      *name,
                                   const typename OBJ::value_type&  value,
                                   bslma::TestAllocator            *oa,
                                   bsl::true_type)
{
    const int VID = testValueId(value);

    const OBJ A(bsl::allocator_arg, oa, value);
    const OBJ B(bsl::allocator_arg, oa, bsl::in_place, value);

    ASSERTV(name, holdsValue(A, VID));
    ASSERTV(name, holdsValue(B, VID));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorValueCopyConstruction(const char *,
                                            const typename OBJ::value_type&,
                                            bslma::TestAllocator *,
                                            bsl::false_type)
{
}

/// Exercise the constructors that copy a value.
template <class OBJ>
void exerciseValueCopyConstruction(const char           *name,
                                   bslma::TestAllocator *oa,
                                   bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    TestValueHolder<Value> value(1, oa);
    const Value&           V   = value.object();
    const int              VID = testValueId(V);

    const OBJ A(V);
    const OBJ B(bsl::in_place, V);

    ASSERTV(name, holdsValue(A, VID));
    ASSERTV(name, holdsValue(B, VID));

    exerciseAllocatorValueCopyConstruction<OBJ>(name,
                                                V,
                                                oa,
                                                isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseValueCopyConstruction(const char *,
                                   bslma::TestAllocator *,
                                   bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that move a value.
template <class OBJ>
void exerciseAllocatorValueMoveConstruction(const char           *name,
                                            bslma::TestAllocator *oa,
                                            bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    TestValueHolder<Value> value1(1, oa);
    TestValueHolder<Value> value2(2, oa);
    const int              ID1 = testValueId(value1.object());
    const int              ID2 = testValueId(value2.object());

    const OBJ A(bsl::allocator_arg, oa, MoveUtil::move(value1.object()));
    const OBJ B(bsl::allocator_arg,
                oa,
                bsl::in_place,
                MoveUtil::move(value2.object()));

    ASSERTV(name, holdsValue(A, ID1));
    ASSERTV(name, holdsValue(B, ID2));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorValueMoveConstruction(const char *,
                                            bslma::TestAllocator *,
                                            bsl::false_type)
{
}

/// Exercise the constructors that move a value.
template <class OBJ>
void exerciseValueMoveConstruction(const char           *name,
                                   bslma::TestAllocator *oa,
                                   bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    TestValueHolder<Value> value1(1, oa);
    TestValueHolder<Value> value2(2, oa);
    const int              ID1 = testValueId(value1.object());
    const int              ID2 = testValueId(value2.object());

    const OBJ A(MoveUtil::move(value1.object()));
    const OBJ B(bsl::in_place, MoveUtil::move(value2.object()));

    ASSERTV(name, holdsValue(A, ID1));
    ASSERTV(name, holdsValue(B, ID2));

    exerciseAllocatorValueMoveConstruction<OBJ>(name,
                                                oa,
                                                isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseValueMoveConstruction(const char *,
                                   bslma::TestAllocator *,
                                   bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that build the value from an
/// `int`.
template <class OBJ>
void exerciseAllocatorValueIntConstruction(const char           *name,
                                           bslma::TestAllocator *oa,
                                           bsl::true_type)
{
    const OBJ A(bsl::allocator_arg, oa, 5);
    const OBJ B(bsl::allocator_arg, oa, bsl::in_place, 6);

    ASSERTV(name, holdsValue(A, 5));
    ASSERTV(name, holdsValue(B, 6));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorValueIntConstruction(const char *,
                                           bslma::TestAllocator *,
                                           bsl::false_type)
{
}

/// Exercise the constructors that build the value from an `int`.
template <class OBJ>
void exerciseValueIntConstruction(const char           *name,
                                  bslma::TestAllocator *oa,
                                  bsl::true_type)
{
    const OBJ A(1);
    const OBJ B(bsl::in_place, 2);

    ASSERTV(name, holdsValue(A, 1));
    ASSERTV(name, holdsValue(B, 2));

    exerciseAllocatorValueIntConstruction<OBJ>(name,
                                               oa,
                                               isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseValueIntConstruction(const char *,
                                  bslma::TestAllocator *,
                                  bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that convert from a
/// `bsl::expected<int, int>`.
template <class OBJ>
void exerciseAllocatorConvertingConstruction(const char           *name,
                                             bslma::TestAllocator *oa,
                                             bsl::true_type)
{
    typedef bsl::expected<int, int> Source;

    const Source VS(1);
    const Source ES(bsl::unexpect, 3);
    Source       vs(2);
    Source       es(bsl::unexpect, 4);

    const OBJ A(bsl::allocator_arg, oa, VS);
    const OBJ B(bsl::allocator_arg, oa, ES);
    const OBJ C(bsl::allocator_arg, oa, MoveUtil::move(vs));
    const OBJ D(bsl::allocator_arg, oa, MoveUtil::move(es));

    ASSERTV(name, holdsValue(A, 1));
    ASSERTV(name, holdsError(B, 3));
    ASSERTV(name, holdsValue(C, 2));
    ASSERTV(name, holdsError(D, 4));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == D.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorConvertingConstruction(const char *,
                                             bslma::TestAllocator *,
                                             bsl::false_type)
{
}

/// Exercise the constructors that convert from a `bsl::expected<int, int>`,
/// in each state.
template <class OBJ>
void exerciseConvertingConstruction(const char           *name,
                                    bslma::TestAllocator *oa,
                                    bsl::true_type)
{
    typedef bsl::expected<int, int> Source;

    const Source VS(1);
    const Source ES(bsl::unexpect, 3);
    Source       vs(2);
    Source       es(bsl::unexpect, 4);

    const OBJ A(VS);
    const OBJ B(ES);
    const OBJ C(MoveUtil::move(vs));
    const OBJ D(MoveUtil::move(es));

    ASSERTV(name, holdsValue(A, 1));
    ASSERTV(name, holdsError(B, 3));
    ASSERTV(name, holdsValue(C, 2));
    ASSERTV(name, holdsError(D, 4));

    exerciseAllocatorConvertingConstruction<OBJ>(name,
                                                 oa,
                                                 isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseConvertingConstruction(const char *,
                                    bslma::TestAllocator *,
                                    bsl::false_type)
{
}

/// Exercise assignment from a `const` value, to each state.
template <class OBJ>
void exerciseValueCopyAssignment(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>   target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Value> value(2, oa);
        OBJ&                   mX = target.object();
        const Value&           V  = value.object();

        OBJ& result = (mX = V);

        ASSERTV(name, ti, &mX == &result);
        ASSERTV(name, ti, holdsValue(mX, testValueId(V)));
    }
}

template <class OBJ>
void exerciseValueCopyAssignment(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise assignment from a value rvalue, to each state.
template <class OBJ>
void exerciseValueMoveAssignment(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>   target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Value> value(2, oa);
        OBJ&                   mX  = target.object();
        const int              VID = testValueId(value.object());

        OBJ& result = (mX = MoveUtil::move(value.object()));

        ASSERTV(name, ti, &mX == &result);
        ASSERTV(name, ti, holdsValue(mX, VID));
    }
}

template <class OBJ>
void exerciseValueMoveAssignment(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise `emplace` from a `const` value, on each state.
template <class OBJ>
void exerciseEmplaceCopy(const char           *name,
                         bslma::TestAllocator *oa,
                         bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>   target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Value> value(2, oa);
        OBJ&                   mX = target.object();
        const Value&           V  = value.object();

        Value& result = mX.emplace(V);

        ASSERTV(name, ti, holdsValue(mX, testValueId(V)));
        ASSERTV(name, ti, &*mX == &result);
    }
}

template <class OBJ>
void exerciseEmplaceCopy(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise `emplace` from a value rvalue, on each state.
template <class OBJ>
void exerciseEmplaceMove(const char           *name,
                         bslma::TestAllocator *oa,
                         bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ>   target(k_TARGET_IDS[ti], oa);
        TestValueHolder<Value> value(2, oa);
        OBJ&                   mX  = target.object();
        const int              VID = testValueId(value.object());

        Value& result = mX.emplace(MoveUtil::move(value.object()));

        ASSERTV(name, ti, holdsValue(mX, VID));
        ASSERTV(name, ti, &*mX == &result);
    }
}

template <class OBJ>
void exerciseEmplaceMove(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise `emplace` from an `int`, on each state.
template <class OBJ>
void exerciseEmplaceInt(const char           *name,
                        bslma::TestAllocator *oa,
                        bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> target(k_TARGET_IDS[ti], oa);
        OBJ&                 mX = target.object();

        Value& result = mX.emplace(7);

        ASSERTV(name, ti, holdsValue(mX, 7));
        ASSERTV(name, ti, &*mX == &result);
    }
}

template <class OBJ>
void exerciseEmplaceInt(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise `emplace` with no arguments, on each state.
template <class OBJ>
void exerciseEmplaceDefault(const char           *name,
                            bslma::TestAllocator *oa,
                            bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> target(k_TARGET_IDS[ti], oa);
        OBJ&                 mX = target.object();

        Value& result = mX.emplace();

        ASSERTV(name, ti, mX.has_value());
        ASSERTV(name, ti, &*mX == &result);
    }
}

template <class OBJ>
void exerciseEmplaceDefault(const char *,
                            bslma::TestAllocator *,
                            bsl::false_type)
{
}

/// Exercise `operator*` and `operator->`, which every `OBJ` with a non-`void`
/// value supports.
template <class OBJ>
void exerciseValueObservers(const char *name, bslma::TestAllocator *oa)
{
    TestValueHolder<OBJ> value(k_VALUE1, oa);
    OBJ&                 mX  = value.object();
    const OBJ&           X   = mX;
    const int            VID = testValueId(*X);

    ASSERTV(name, VID == testValueId(*mX));
    ASSERTV(name, VID == testValueId(*mX.operator->()));
    ASSERTV(name, VID == testValueId(*X.operator->()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    ASSERTV(name, VID == testValueId(*std::move(mX)));
    ASSERTV(name, VID == testValueId(*std::move(X)));
#endif
}

/// Check that calling the specified `accessor` throws a
/// `bsl::bad_expected_access` holding the error identified by the specified
/// `id`; the specified `name` identifies the `expected` type in any failure.
#ifdef BDE_BUILD_TARGET_EXC
#define EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, id, accessor)                 \
    do {                                                                      \
        bool caught = false;                                                  \
        BSLS_TRY {                                                            \
            (void)(accessor);                                                 \
        }                                                                     \
        BSLS_CATCH(const bsl::bad_expected_access<Error>& e) {                \
            caught = true;                                                    \
            ASSERTV(name, (id) == testValueId(e.error()));                    \
        }                                                                     \
        ASSERTV(name, caught);                                                \
    } while (false)
#else
#define EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, id, accessor)                 \
    do {                                                                      \
    } while (false)
#endif

/// Exercise `value`, which returns the value or throws the error.
template <class OBJ>
void exerciseValue(const char *name, bslma::TestAllocator *oa, bsl::true_type)
{
    typedef typename OBJ::error_type Error;

    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    OBJ&                 mV  = value.object();
    const OBJ&           V   = mV;
    OBJ&                 mE  = error.object();
    const OBJ&           E   = mE;
    const int            VID = testValueId(*V);
    const int            EID = testValueId(E.error());

    ASSERTV(name, VID == testValueId(mV.value()));
    ASSERTV(name, VID == testValueId(V.value()));
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, mE.value());
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, E.value());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    ASSERTV(name, VID == testValueId(std::move(mV).value()));
    ASSERTV(name, VID == testValueId(std::move(V).value()));
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, std::move(E).value());
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, std::move(mE).value());
#endif
}

template <class OBJ>
void exerciseValue(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise `value_or` on an lvalue object, in each state.
template <class OBJ>
void exerciseValueOrLvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    TestValueHolder<OBJ>   value(k_VALUE1, oa);
    TestValueHolder<OBJ>   error(k_ERROR1, oa);
    TestValueHolder<Value> other(2, oa);
    const OBJ&             V   = value.object();
    const OBJ&             E   = error.object();
    const Value&           O   = other.object();
    const int              VID = testValueId(*V);
    const int              OID = testValueId(O);

    ASSERTV(name, VID == testValueId(V.value_or(O)));
    ASSERTV(name, OID == testValueId(E.value_or(O)));
}

template <class OBJ>
void exerciseValueOrLvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// Exercise `value_or` on an rvalue object, in each state.
template <class OBJ>
void exerciseValueOrRvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    typedef typename OBJ::value_type Value;

    TestValueHolder<OBJ>   value(k_VALUE1, oa);
    TestValueHolder<OBJ>   error(k_ERROR1, oa);
    TestValueHolder<Value> other1(1, oa);
    TestValueHolder<Value> other2(2, oa);
    const int              VID = testValueId(*value.object());
    const int              OID = testValueId(other2.object());

    ASSERTV(name, VID == testValueId(std::move(value.object()).value_or(
                                             std::move(other1.object()))));
    ASSERTV(name, OID == testValueId(std::move(error.object()).value_or(
                                             std::move(other2.object()))));
#else
    (void)name;
    (void)oa;
#endif
}

template <class OBJ>
void exerciseValueOrRvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// Exercise the operators that compare an `expected` with a value.
template <class OBJ>
void exerciseValueEquality(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    for (int i = 0; i < k_NUM_STATES; ++i) {
        for (int j = 1; j <= 2; ++j) {
            TestValueHolder<OBJ>   x(k_TARGET_IDS[i], oa);
            TestValueHolder<Value> v(j, oa);
            const OBJ&             X = x.object();
            const Value&           V = v.object();

            const bool EQUAL = holdsValue(X, testValueId(V));

            ASSERTV(name, i, j, EQUAL == (X == V));
            ASSERTV(name, i, j, EQUAL == (V == X));
            ASSERTV(name, i, j, EQUAL == !(X != V));
            ASSERTV(name, i, j, EQUAL == !(V != X));
        }
    }
}

template <class OBJ>
void exerciseValueEquality(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// Exercise the monadic operations on the specified lvalue `object`, which
/// may be `const`, checking that each identity functor reproduces its state.
template <class OBJ, class OBJECT>
void exerciseMonadicOn(const char *name, OBJECT& object)
{
    const ObservedState S = observe(object);

    ASSERTV(name, matches(object.and_then(AndThenIdentity<OBJ>()), S));
    ASSERTV(name, matches(object.or_else(OrElseIdentity<OBJ>()), S));
    ASSERTV(name, matches(object.transform(TransformIdentity<OBJ>()), S));
    ASSERTV(name, matches(object.transform_error(
                                             TransformErrorIdentity<OBJ>()),
                          S));
}

/// Exercise the monadic operations on lvalue and `const` rvalue objects, in
/// each state.
template <class OBJ>
void exerciseMonadicLvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> holder(k_TARGET_IDS[ti], oa);
        OBJ&                 mX = holder.object();
        const OBJ&           X  = mX;

        exerciseMonadicOn<OBJ>(name, mX);
        exerciseMonadicOn<OBJ>(name, X);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        const ObservedState S = observe(X);

        ASSERTV(name, matches(std::move(X).and_then(AndThenIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).or_else(OrElseIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).transform(
                                                  TransformIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).transform_error(
                                             TransformErrorIdentity<OBJ>()),
                              S));
#endif
    }
}

template <class OBJ>
void exerciseMonadicLvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

/// Exercise the monadic operations on non-`const` rvalue objects, in each
/// state.
template <class OBJ>
void exerciseMonadicRvalue(const char           *name,
                           bslma::TestAllocator *oa,
                           bsl::true_type)
{
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> a(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> b(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> c(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> d(k_TARGET_IDS[ti], oa);
        const ObservedState  S = observe(a.object());

        ASSERTV(name, matches(std::move(a.object()).and_then(
                                                    AndThenIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(b.object()).or_else(
                                                     OrElseIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(c.object()).transform(
                                                  TransformIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(d.object()).transform_error(
                                             TransformErrorIdentity<OBJ>()),
                              S));
    }
#else
    (void)name;
    (void)oa;
#endif
}

template <class OBJ>
void exerciseMonadicRvalue(const char *,
                           bslma::TestAllocator *,
                           bsl::false_type)
{
}

                 // ==========================================
                 // exerciseAllOperations<A, B>, `void` values
                 // ==========================================

// Each function below exercises a group of members of the (template
// parameter) `OBJ`, a specialization of `bsl::expected<void, E>`, in the
// manner described for the shared parts above.  `exerciseDefaultConstruction`
// serves `void` values unchanged.

/// Exercise the allocator-extended constructors that convert from a
/// `bsl::expected<void, int>`.
template <class OBJ>
void exerciseAllocatorVoidConvertingConstruction(const char           *name,
                                                 bslma::TestAllocator *oa,
                                                 bsl::true_type)
{
    typedef bsl::expected<void, int> Source;

    const Source VS;
    const Source ES(bsl::unexpect, 3);
    Source       vs;
    Source       es(bsl::unexpect, 4);

    const OBJ A(bsl::allocator_arg, oa, VS);
    const OBJ B(bsl::allocator_arg, oa, ES);
    const OBJ C(bsl::allocator_arg, oa, MoveUtil::move(vs));
    const OBJ D(bsl::allocator_arg, oa, MoveUtil::move(es));

    ASSERTV(name, holdsValue(A, 0));
    ASSERTV(name, holdsError(B, 3));
    ASSERTV(name, holdsValue(C, 0));
    ASSERTV(name, holdsError(D, 4));
    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == D.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorVoidConvertingConstruction(const char *,
                                                 bslma::TestAllocator *,
                                                 bsl::false_type)
{
}

/// Exercise the constructors that convert from a `bsl::expected<void, int>`,
/// in each state.
template <class OBJ>
void exerciseVoidConvertingConstruction(const char           *name,
                                        bslma::TestAllocator *oa,
                                        bsl::true_type)
{
    typedef bsl::expected<void, int> Source;

    const Source VS;
    const Source ES(bsl::unexpect, 3);
    Source       vs;
    Source       es(bsl::unexpect, 4);

    const OBJ A(VS);
    const OBJ B(ES);
    const OBJ C(MoveUtil::move(vs));
    const OBJ D(MoveUtil::move(es));

    ASSERTV(name, holdsValue(A, 0));
    ASSERTV(name, holdsError(B, 3));
    ASSERTV(name, holdsValue(C, 0));
    ASSERTV(name, holdsError(D, 4));

    exerciseAllocatorVoidConvertingConstruction<OBJ>(name,
                                                     oa,
                                                     isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseVoidConvertingConstruction(const char *,
                                        bslma::TestAllocator *,
                                        bsl::false_type)
{
}

/// Exercise `emplace`, which every `OBJ` with a `void` value supports, on
/// each state.
template <class OBJ>
void exerciseVoidEmplace(const char *name, bslma::TestAllocator *oa)
{
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> target(k_TARGET_IDS[ti], oa);
        OBJ&                 mX = target.object();

        mX.emplace();

        ASSERTV(name, ti, holdsValue(mX, 0));
    }
}

/// Exercise `value`, which returns nothing or throws the error.
template <class OBJ>
void exerciseVoidValue(const char           *name,
                       bslma::TestAllocator *oa,
                       bsl::true_type)
{
    typedef typename OBJ::error_type Error;

    TestValueHolder<OBJ> value(k_VALUE1, oa);
    TestValueHolder<OBJ> error(k_ERROR1, oa);
    OBJ&                 mV  = value.object();
    const OBJ&           V   = mV;
    OBJ&                 mE  = error.object();
    const OBJ&           E   = mE;
    const int            EID = testValueId(E.error());

    V.value();
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, E.value());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    std::move(mV).value();
    EXPECTED_ASSERT_THROWS_BAD_ACCESS(name, EID, std::move(mE).value());
#endif
    ASSERTV(name, holdsValue(V, 0));
}

template <class OBJ>
void exerciseVoidValue(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise the monadic operations on the specified lvalue `object`, which
/// has a `void` value and may be `const`, checking that each identity functor
/// reproduces its state.
template <class OBJ, class OBJECT>
void exerciseVoidMonadicOn(const char *name, OBJECT& object)
{
    const ObservedState S = observe(object);

    ASSERTV(name, matches(object.and_then(VoidAndThenIdentity<OBJ>()), S));
    ASSERTV(name, matches(object.or_else(OrElseIdentity<OBJ>()), S));
    ASSERTV(name, matches(object.transform(VoidTransformIdentity<OBJ>()),
                          S));
    ASSERTV(name, matches(object.transform_error(
                                             TransformErrorIdentity<OBJ>()),
                          S));
}

/// Exercise the monadic operations on lvalue and `const` rvalue objects with
/// a `void` value, in each state.
template <class OBJ>
void exerciseVoidMonadicLvalue(const char           *name,
                               bslma::TestAllocator *oa,
                               bsl::true_type)
{
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> holder(k_TARGET_IDS[ti], oa);
        OBJ&                 mX = holder.object();
        const OBJ&           X  = mX;

        exerciseVoidMonadicOn<OBJ>(name, mX);
        exerciseVoidMonadicOn<OBJ>(name, X);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        const ObservedState S = observe(X);

        ASSERTV(name, matches(std::move(X).and_then(
                                                VoidAndThenIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).or_else(OrElseIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).transform(
                                              VoidTransformIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(X).transform_error(
                                             TransformErrorIdentity<OBJ>()),
                              S));
#endif
    }
}

template <class OBJ>
void exerciseVoidMonadicLvalue(const char *,
                               bslma::TestAllocator *,
                               bsl::false_type)
{
}

/// Exercise the monadic operations on non-`const` rvalue objects with a
/// `void` value, in each state.
template <class OBJ>
void exerciseVoidMonadicRvalue(const char           *name,
                               bslma::TestAllocator *oa,
                               bsl::true_type)
{
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    for (int ti = 0; ti < k_NUM_STATES; ++ti) {
        TestValueHolder<OBJ> a(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> b(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> c(k_TARGET_IDS[ti], oa);
        TestValueHolder<OBJ> d(k_TARGET_IDS[ti], oa);
        const ObservedState  S = observe(a.object());

        ASSERTV(name, matches(std::move(a.object()).and_then(
                                                VoidAndThenIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(b.object()).or_else(
                                                     OrElseIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(c.object()).transform(
                                              VoidTransformIdentity<OBJ>()),
                              S));
        ASSERTV(name, matches(std::move(d.object()).transform_error(
                                             TransformErrorIdentity<OBJ>()),
                              S));
    }
#else
    (void)name;
    (void)oa;
#endif
}

template <class OBJ>
void exerciseVoidMonadicRvalue(const char *,
                               bslma::TestAllocator *,
                               bsl::false_type)
{
}

                // ===========================================
                // exerciseAllOperations<A, B>, free functions
                // ===========================================

/// Exercise the allocator-extended `bsl::make_unexpected_error` with the
/// specified `error`.
template <class OBJ>
void exerciseAllocatorMakeUnexpected(const char                      *name,
                                     const typename OBJ::error_type&  error,
                                     bslma::TestAllocator            *oa,
                                     bsl::true_type)
{
    typedef typename OBJ::value_type Value;

    const OBJ A = bsl::make_unexpected_error<Value>(bsl::allocator_arg,
                                                    oa,
                                                    error);

    ASSERTV(name, holdsError(A, testValueId(error)));
    ASSERTV(name, oa == A.get_allocator().mechanism());
}

template <class OBJ>
void exerciseAllocatorMakeUnexpected(const char *,
                                     const typename OBJ::error_type&,
                                     bslma::TestAllocator *,
                                     bsl::false_type)
{
}

/// Exercise `bsl::make_unexpected_error` with a `const` error.
template <class OBJ>
void exerciseMakeUnexpectedCopy(const char           *name,
                                bslma::TestAllocator *oa,
                                bsl::true_type)
{
    typedef typename OBJ::value_type Value;
    typedef typename OBJ::error_type Error;

    TestValueHolder<Error> error(3, oa);
    const Error&           E = error.object();

    const OBJ A = bsl::make_unexpected_error<Value>(E);

    ASSERTV(name, holdsError(A, testValueId(E)));

    exerciseAllocatorMakeUnexpected<OBJ>(name, E, oa, isAllocatorAware<OBJ>());
}

template <class OBJ>
void exerciseMakeUnexpectedCopy(const char *,
                                bslma::TestAllocator *,
                                bsl::false_type)
{
}

/// Exercise `bsl::make_unexpected_error` with an error passed through
/// `bslmf::MovableRefUtil::move`.
template <class OBJ>
void exerciseMakeUnexpectedMove(const char           *name,
                                bslma::TestAllocator *oa,
                                bsl::true_type)
{
    typedef typename OBJ::value_type Value;
    typedef typename OBJ::error_type Error;

    TestValueHolder<Error> error(3, oa);
    const int              EID = testValueId(error.object());

    const OBJ A =
             bsl::make_unexpected_error<Value>(MoveUtil::move(error.object()));

    ASSERTV(name, holdsError(A, EID));
}

template <class OBJ>
void exerciseMakeUnexpectedMove(const char *,
                                bslma::TestAllocator *,
                                bsl::false_type)
{
}

                          // ========================
                          // struct ExpectedExerciser
                          // ========================

/// Return the specified `COND` as a `bsl::integral_constant` object.
#define EXPECTED_GATE(COND) bsl::integral_constant<bool, (COND)>()

/// This class template exercises every public member of
/// `bsl::expected<VALUE, ERROR>`, and every free function that operates on
/// it, that the (template parameters) `VALUE` and `ERROR` support.  Each
/// gate below mirrors the constraint the component places on the members it
/// guards, so a member is called exactly when the component offers it.
template <class VALUE, class ERROR>
struct ExpectedExerciser {

    // TYPES
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef TestTypeCapabilities<VALUE> VCaps;
    typedef TestTypeCapabilities<ERROR> ECaps;

    // CLASS DATA
    static const bool k_DV  = VCaps::DefaultConstructible::value;
    static const bool k_IV  = VCaps::ConstructibleFromInt::value;
    static const bool k_CV  = VCaps::CopyConstructible::value;
    static const bool k_MV  = VCaps::MoveConstructible::value;
    static const bool k_CAV = VCaps::CopyAssignable::value;
    static const bool k_MAV = VCaps::MoveAssignable::value;
    static const bool k_SWV = VCaps::Swappable::value;
    static const bool k_EQV = VCaps::EqualityComparable::value;

    static const bool k_DE  = ECaps::DefaultConstructible::value;
    static const bool k_IE  = ECaps::ConstructibleFromInt::value;
    static const bool k_CE  = ECaps::CopyConstructible::value;
    static const bool k_ME  = ECaps::MoveConstructible::value;
    static const bool k_CAE = ECaps::CopyAssignable::value;
    static const bool k_MAE = ECaps::MoveAssignable::value;
    static const bool k_SWE = ECaps::Swappable::value;
    static const bool k_EQE = ECaps::EqualityComparable::value;

    // `true` if either the value or the error is nothrow move constructible,
    // which the assignments and `swap` need to restore a state on failure
    static const bool k_NM = bsl::is_nothrow_move_constructible<VALUE>::value
                          || bsl::is_nothrow_move_constructible<ERROR>::value;

    // Whether the value can be built, without throwing, from each argument
    static const bool k_NT_CV =
         bsl::Expected_IsNothrowConstructible<VALUE, const VALUE&>::value;
    static const bool k_NT_MV =
                bsl::Expected_IsNothrowConstructible<VALUE, VALUE>::value;
    static const bool k_NT_IV =
                  bsl::Expected_IsNothrowConstructible<VALUE, int>::value;
    static const bool k_NT_DV =
                       bsl::Expected_IsNothrowConstructible<VALUE>::value;

    // `true` if `Obj` can be converted from another `bsl::expected`: before
    // C++17 an allocator-aware `Obj` needs both types movable for that, and
    // in C++03 every `Obj` needs both copyable (see {Pre-C++20 Differences}
    // in the component header)
    static const bool k_CONVERTIBLE =
#if BSLS_COMPILERFEATURES_CPLUSPLUS >= 201703L
                                      true;
#elif defined(BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES)
                 !bslma::UsesBslmaAllocator<Obj>::value || (k_MV && k_ME);
#else
                                      k_CV && k_CE;
#endif

    // `true` if an `Obj` can be returned by value: C++17 needs nothing, C++11
    // needs `Obj` movable, and C++03 needs it copyable
    static const bool k_RETURNABLE =
#if BSLS_COMPILERFEATURES_CPLUSPLUS >= 201703L
                                     true;
#elif defined(BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES)
                                     k_MV && k_ME;
#else
                                     k_CV && k_CE;
#endif

    // `true` if an assignment that changes the state can set the replaced
    // value (`k_SETS_ASIDE_V`) or error (`k_SETS_ASIDE_E`) aside: in C++03
    // `Obj` copies it (see {Pre-C++20 Differences} in the component header)
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
    static const bool k_SETS_ASIDE_V = true;
    static const bool k_SETS_ASIDE_E = true;
#else
    static const bool k_SETS_ASIDE_V = k_CV;
    static const bool k_SETS_ASIDE_E = k_CE;
#endif

    // Whether the error can be built, without throwing, from each argument
    static const bool k_NT_CE =
         bsl::Expected_IsNothrowConstructible<ERROR, const ERROR&>::value;
    static const bool k_NT_ME =
                bsl::Expected_IsNothrowConstructible<ERROR, ERROR>::value;

    // CLASS METHODS

    /// Exercise `Obj`; the specified `name` identifies it in any failure,
    /// and the specified `oa` is supplied to the objects it creates.
    static void run(const char *name, bslma::TestAllocator *oa)
    {
        checkTestTypeCapabilities<VALUE>();
        checkTestTypeCapabilities<ERROR>();

        exerciseDefaultConstruction<Obj>(name, oa, EXPECTED_GATE(k_DV));
        exerciseValueCopyConstruction<Obj>(name, oa, EXPECTED_GATE(k_CV));
        exerciseValueMoveConstruction<Obj>(name, oa, EXPECTED_GATE(k_MV));
        exerciseValueIntConstruction<Obj>(name, oa, EXPECTED_GATE(k_IV));
        exerciseConvertingConstruction<Obj>(
                               name,
                               oa,
                               EXPECTED_GATE(k_IV && k_IE && k_CONVERTIBLE));
        exerciseErrorCopyConstruction<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseErrorMoveConstruction<Obj>(name, oa, EXPECTED_GATE(k_ME));
        exerciseErrorIntConstruction<Obj>(name, oa, EXPECTED_GATE(k_IE));
        exerciseErrorDefaultConstruction<Obj>(name, oa, EXPECTED_GATE(k_DE));
        exerciseCopyConstruction<Obj>(name, oa, EXPECTED_GATE(k_CV && k_CE));
        exerciseMoveConstruction<Obj>(name, oa, EXPECTED_GATE(k_MV && k_ME));

        exerciseCopyAssignment<Obj>(
                   name,
                   oa,
                   EXPECTED_GATE(k_CV && k_CAV && k_CE && k_CAE && k_NM));
        exerciseMoveAssignment<Obj>(
                   name,
                   oa,
                   EXPECTED_GATE(k_MV && k_MAV && k_ME && k_MAE && k_NM &&
                                 k_SETS_ASIDE_V && k_SETS_ASIDE_E));
        exerciseValueCopyAssignment<Obj>(
                               name,
                               oa,
                               EXPECTED_GATE(k_CV && k_CAV &&
                                             (k_NT_CV || k_NM) &&
                                             k_SETS_ASIDE_E));
        exerciseValueMoveAssignment<Obj>(
                               name,
                               oa,
                               EXPECTED_GATE(k_MV && k_MAV &&
                                             (k_NT_MV || k_NM) &&
                                             k_SETS_ASIDE_E));
        exerciseErrorCopyAssignment<Obj>(
                               name,
                               oa,
                               EXPECTED_GATE(k_CE && k_CAE &&
                                             (k_NT_CE || k_NM) &&
                                             k_SETS_ASIDE_V));
        exerciseErrorMoveAssignment<Obj>(
                               name,
                               oa,
                               EXPECTED_GATE(k_ME && k_MAE &&
                                             (k_NT_ME || k_NM) &&
                                             k_SETS_ASIDE_V));
        exerciseEmplaceCopy<Obj>(name, oa, EXPECTED_GATE(k_CV && k_NT_CV));
        exerciseEmplaceMove<Obj>(name, oa, EXPECTED_GATE(k_MV && k_NT_MV));
        exerciseEmplaceInt<Obj>(name, oa, EXPECTED_GATE(k_IV && k_NT_IV));
        exerciseEmplaceDefault<Obj>(name,
                                    oa,
                                    EXPECTED_GATE(k_DV && k_NT_DV));
        exerciseSwap<Obj>(
            name,
            oa,
            EXPECTED_GATE(k_SWV && k_SWE && k_MV && k_ME && k_NM));

        exerciseErrorObservers<Obj>(name, oa);
        exerciseValueObservers<Obj>(name, oa);
        exerciseValue<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseValueOrLvalue<Obj>(name, oa, EXPECTED_GATE(k_CV));
        exerciseValueOrRvalue<Obj>(name, oa, EXPECTED_GATE(k_MV));
        exerciseErrorOrLvalue<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseErrorOrRvalue<Obj>(name, oa, EXPECTED_GATE(k_ME));
        exerciseMonadicLvalue<Obj>(name, oa, EXPECTED_GATE(k_CV && k_CE));
        exerciseMonadicRvalue<Obj>(name, oa, EXPECTED_GATE(k_MV && k_ME));

        exerciseExpectedEquality<Obj>(name,
                                      oa,
                                      EXPECTED_GATE(k_EQV && k_EQE));
        exerciseValueEquality<Obj>(name, oa, EXPECTED_GATE(k_EQV));
        exerciseErrorEquality<Obj>(name, oa, EXPECTED_GATE(k_EQE));
        exerciseMakeUnexpectedCopy<Obj>(name,
                                        oa,
                                        EXPECTED_GATE(k_CE && k_RETURNABLE));
        exerciseMakeUnexpectedMove<Obj>(name,
                                        oa,
                                        EXPECTED_GATE(k_ME && k_RETURNABLE));
    }
};

/// This partial specialization exercises `bsl::expected<void, ERROR>`.
template <class ERROR>
struct ExpectedExerciser<void, ERROR> {

    // TYPES
    typedef bsl::expected<void, ERROR>  Obj;
    typedef TestTypeCapabilities<ERROR> ECaps;

    // CLASS DATA
    static const bool k_DE  = ECaps::DefaultConstructible::value;
    static const bool k_IE  = ECaps::ConstructibleFromInt::value;
    static const bool k_CE  = ECaps::CopyConstructible::value;
    static const bool k_ME  = ECaps::MoveConstructible::value;
    static const bool k_CAE = ECaps::CopyAssignable::value;
    static const bool k_MAE = ECaps::MoveAssignable::value;
    static const bool k_SWE = ECaps::Swappable::value;
    static const bool k_EQE = ECaps::EqualityComparable::value;

    // `true` if an `Obj` can be returned by value; see the primary template
    static const bool k_RETURNABLE =
#if BSLS_COMPILERFEATURES_CPLUSPLUS >= 201703L
                                     true;
#elif defined(BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES)
                                     k_ME;
#else
                                     k_CE;
#endif

    // CLASS METHODS

    /// Exercise `Obj`; the specified `name` identifies it in any failure,
    /// and the specified `oa` is supplied to the objects it creates.
    static void run(const char *name, bslma::TestAllocator *oa)
    {
        checkTestTypeCapabilities<ERROR>();

        exerciseDefaultConstruction<Obj>(name, oa, bsl::true_type());
        exerciseVoidConvertingConstruction<Obj>(name,
                                                oa,
                                                EXPECTED_GATE(k_IE));
        exerciseErrorCopyConstruction<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseErrorMoveConstruction<Obj>(name, oa, EXPECTED_GATE(k_ME));
        exerciseErrorIntConstruction<Obj>(name, oa, EXPECTED_GATE(k_IE));
        exerciseErrorDefaultConstruction<Obj>(name, oa, EXPECTED_GATE(k_DE));
        exerciseCopyConstruction<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseMoveConstruction<Obj>(name, oa, EXPECTED_GATE(k_ME));

        exerciseCopyAssignment<Obj>(name, oa, EXPECTED_GATE(k_CE && k_CAE));
        exerciseMoveAssignment<Obj>(name, oa, EXPECTED_GATE(k_ME && k_MAE));
        exerciseErrorCopyAssignment<Obj>(name,
                                         oa,
                                         EXPECTED_GATE(k_CE && k_CAE));
        exerciseErrorMoveAssignment<Obj>(name,
                                         oa,
                                         EXPECTED_GATE(k_ME && k_MAE));
        exerciseVoidEmplace<Obj>(name, oa);
        exerciseSwap<Obj>(name, oa, EXPECTED_GATE(k_SWE && k_ME));

        exerciseErrorObservers<Obj>(name, oa);
        exerciseVoidValue<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseErrorOrLvalue<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseErrorOrRvalue<Obj>(name, oa, EXPECTED_GATE(k_ME));
        exerciseVoidMonadicLvalue<Obj>(name, oa, EXPECTED_GATE(k_CE));
        exerciseVoidMonadicRvalue<Obj>(name, oa, EXPECTED_GATE(k_ME));

        exerciseExpectedEquality<Obj>(name, oa, EXPECTED_GATE(k_EQE));
        exerciseErrorEquality<Obj>(name, oa, EXPECTED_GATE(k_EQE));
        exerciseMakeUnexpectedCopy<Obj>(name,
                                        oa,
                                        EXPECTED_GATE(k_CE && k_RETURNABLE));
        exerciseMakeUnexpectedMove<Obj>(name,
                                        oa,
                                        EXPECTED_GATE(k_ME && k_RETURNABLE));
    }
};

#undef EXPECTED_GATE
#undef EXPECTED_ASSERT_THROWS_BAD_ACCESS

                        // ===========================
                        // exerciseAllOperations<A, B>
                        // ===========================

/// Exercise `bsl::expected<VALUE, ERROR>` with a fresh object allocator.
template <class VALUE, class ERROR>
void exerciseExpected()
{
    bslma::TestAllocator oa("object");

    ExpectedExerciser<VALUE, ERROR>::run(
                           bsls::NameOf<bsl::expected<VALUE, ERROR> >().name(),
                           &oa);

    ASSERTV(oa.numBlocksInUse(), 0 == oa.numBlocksInUse());
}

/// This class template exercises `bsl::expected<B, A>`, the reverse of the
/// pair of (template parameter) types `A` and `B`.  Its specializations do
/// nothing when there is no distinct reverse: when `A` is `B`, or `A` is
/// `void`, which cannot be an error type.
template <class A, class B>
struct ExerciseReverse {
    static void run() { exerciseExpected<B, A>(); }
};

template <class A>
struct ExerciseReverse<A, A> {
    static void run() {}
};

template <class B>
struct ExerciseReverse<void, B> {
    static void run() {}
};

/// Exercise every public member of `bsl::expected<A, B>`, and every free
/// function that operates on it, that the (template parameters) `A` and `B`
/// support; then do the same for `bsl::expected<B, A>` if `B` is not `A` and
/// `A` is not `void`.  Check that each object ends in the state it should,
/// and that each object made with an allocator-extended constructor uses the
/// allocator it was given.  The `initializer_list` overloads of the
/// constructors and `emplace` are not exercised: no `bsltf` test type can be
/// built from an `initializer_list`.
template <class A, class B>
void exerciseAllOperations()
{
    exerciseExpected<A, B>();
    ExerciseReverse<A, B>::run();
}

                              // ===============
                              // type-list pairs
                              // ===============

/// This class template is a list of types: the (template parameter) `HEAD`
/// followed by the list `TAIL`, which is another `TypeList` or `TypeListEnd`.
template <class HEAD, class TAIL>
struct TypeList {
};

/// This empty type ends a `TypeList`.
struct TypeListEnd {
};

/// This metafunction provides, as `Type`, the `TypeList` holding the types of
/// the (template parameter) `LIST1` followed by those of `LIST2`.
template <class LIST1, class LIST2>
struct TypeListConcat;

template <class LIST2>
struct TypeListConcat<TypeListEnd, LIST2> {
    typedef LIST2 Type;
};

template <class HEAD, class TAIL, class LIST2>
struct TypeListConcat<TypeList<HEAD, TAIL>, LIST2> {
    typedef TypeList<HEAD, typename TypeListConcat<TAIL, LIST2>::Type> Type;
};

/// This class template calls `exerciseAllOperations<TYPE, T>` for each type
/// `T` in the (template parameter) `LIST`.
template <class TYPE, class LIST>
struct ExercisePairsWith;

template <class TYPE>
struct ExercisePairsWith<TYPE, TypeListEnd> {
    static void run() {}
};

template <class TYPE, class HEAD, class TAIL>
struct ExercisePairsWith<TYPE, TypeList<HEAD, TAIL> > {
    static void run()
    {
        exerciseAllOperations<TYPE, HEAD>();
        ExercisePairsWith<TYPE, TAIL>::run();
    }
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
/// Check that the specified `object`, built from `{first, ...}` with `size`
/// elements, holds the specified `first` and `size`, and -- when `TYPE` is
/// allocator-aware -- uses the specified `allocator`; report failures at the
/// specified `line`.
template <class TYPE>
void checkInitList(int               line,
                   const TYPE&       object,
                   int               first,
                   int               size,
                   bslma::Allocator *allocator,
                   bsl::true_type)
{
    ASSERTV(line, first == object.first());
    ASSERTV(line, size  == object.size());
    ASSERTV(line, allocator == object.allocator());
}

template <class TYPE>
void checkInitList(int               line,
                   const TYPE&       object,
                   int               first,
                   int               size,
                   bslma::Allocator *,
                   bsl::false_type)
{
    ASSERTV(line, first == object.first());
    ASSERTV(line, size  == object.size());
}

/// Exercise the `initializer_list` overloads of `bsl::expected<VALUE,
/// ERROR>` that take an allocator -- the allocator-extended `in_place`
/// constructor, then `emplace` on the object it made -- where the (template
/// parameter) `VALUE` is built from an `initializer_list`.  Do nothing if
/// `bsl::expected<VALUE, ERROR>` is not allocator-aware.
template <class VALUE, class ERROR>
void exerciseAllocatorValueInitList(bsl::false_type)
{
}

template <class VALUE, class ERROR>
void exerciseAllocatorValueInitList(bsl::true_type)
{
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef bsl::integral_constant<
                   bool,
                   bslma::UsesBslmaAllocator<VALUE>::value> IsAllocatorAware;

    bslma::TestAllocator oa("init-list");

    Obj mX(bsl::allocator_arg, &oa, bsl::in_place, {1, 2, 3});
    ASSERT(mX.has_value());
    ASSERT(&oa == mX.get_allocator().mechanism());
    checkInitList(L_, *mX, 1, 3, &oa, IsAllocatorAware());

    mX = bsl::unexpected<ERROR>(bsl::in_place);
    VALUE& ref = mX.emplace({7, 8});
    ASSERT(mX.has_value());
    ASSERT(&ref == &*mX);
    checkInitList(L_, *mX, 7, 2, &oa, IsAllocatorAware());
}

/// Exercise the allocator-extended `unexpect` constructor of
/// `bsl::expected<VALUE, ERROR>` that takes an `initializer_list`, where the
/// (template parameter) `ERROR` is built from one.  Do nothing if
/// `bsl::expected<VALUE, ERROR>` is not allocator-aware.
template <class VALUE, class ERROR>
void exerciseAllocatorErrorInitList(bsl::false_type)
{
}

template <class VALUE, class ERROR>
void exerciseAllocatorErrorInitList(bsl::true_type)
{
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef bsl::integral_constant<
                   bool,
                   bslma::UsesBslmaAllocator<ERROR>::value> IsAllocatorAware;

    bslma::TestAllocator oa("init-list");

    const Obj X(bsl::allocator_arg, &oa, bsl::unexpect, {4, 5});
    ASSERT(!X.has_value());
    ASSERT(&oa == X.get_allocator().mechanism());
    checkInitList(L_, X.error(), 4, 2, &oa, IsAllocatorAware());
}

/// Exercise every `initializer_list` overload of `bsl::expected<VALUE,
/// ERROR>` that builds the value -- the `in_place` constructor, its
/// allocator-extended form, and `emplace` -- where the (template parameter)
/// `VALUE` is built from an `initializer_list`.
template <class VALUE, class ERROR>
void exerciseValueInitList()
{
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef bsl::integral_constant<
                     bool,
                     bslma::UsesBslmaAllocator<VALUE>::value> IsAllocatorAware;
    typedef bsl::integral_constant<bool,
                                   bslma::UsesBslmaAllocator<Obj>::value>
                                                           ObjIsAllocatorAware;

    bslma::Allocator *da = bslma::Default::defaultAllocator();

    {
        const Obj X(bsl::in_place, {1, 2, 3});
        ASSERT(X.has_value());
        checkInitList(L_, *X, 1, 3, da, IsAllocatorAware());
    }
    {
        Obj mX(bsl::unexpect);
        VALUE& ref = mX.emplace({7, 8});
        ASSERT(mX.has_value());
        ASSERT(&ref == &*mX);
        checkInitList(L_, *mX, 7, 2, da, IsAllocatorAware());

        mX.emplace({9});
        checkInitList(L_, *mX, 9, 1, da, IsAllocatorAware());
    }

    exerciseAllocatorValueInitList<VALUE, ERROR>(ObjIsAllocatorAware());
}

/// Exercise every `initializer_list` overload of `bsl::expected<VALUE,
/// ERROR>` that builds the error -- the `unexpect` constructor and its
/// allocator-extended form -- where the (template parameter) `ERROR` is built
/// from an `initializer_list`.  `VALUE` may be `void`.
template <class VALUE, class ERROR>
void exerciseErrorInitList()
{
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef bsl::integral_constant<
                     bool,
                     bslma::UsesBslmaAllocator<ERROR>::value> IsAllocatorAware;
    typedef bsl::integral_constant<bool,
                                   bslma::UsesBslmaAllocator<Obj>::value>
                                                           ObjIsAllocatorAware;

    bslma::Allocator *da = bslma::Default::defaultAllocator();

    const Obj X(bsl::unexpect, {4, 5});
    ASSERT(!X.has_value());
    checkInitList(L_, X.error(), 4, 2, da, IsAllocatorAware());

    exerciseAllocatorErrorInitList<VALUE, ERROR>(ObjIsAllocatorAware());
}
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

/// Check that `bsl::expected<VALUE, ERROR>::rebind<long>` is
/// `bsl::expected<long, ERROR>`.  Note that C++03 has no alias template, so
/// `rebind` is absent there.
template <class VALUE, class ERROR>
void checkRebind()
{
#ifdef BSLS_COMPILERFEATURES_SUPPORT_ALIAS_TEMPLATES
    typedef bsl::expected<VALUE, ERROR> Obj;

    BSLMF_ASSERT((bsl::is_same<typename Obj::template rebind<long>,
                               bsl::expected<long, ERROR> >::value));
#endif
}

/// The first half of the `bsltf` test types that can be the value or error of
/// a `bsl::expected`.  The list is halved so that a test case can compile its
/// expansion over each half in a separate slice.
typedef
    TypeList<bsltf::AllocArgumentType<1>,
    TypeList<bsltf::AllocBitwiseMoveableTestType,
    TypeList<bsltf::AllocEmplacableTestType,
    TypeList<bsltf::AllocTestType,
    TypeList<bsltf::ArgumentType<1>,
    TypeList<bsltf::BitwiseCopyableTestType,
    TypeList<bsltf::BitwiseMoveableTestType,
    TypeList<bsltf::ConvertibleValueWrapper<int>,
    TypeList<bsltf::CopyMoveTracker,
    TypeList<bsltf::EmplacableTestType,
    TypeList<bsltf::EnumeratedTestType::Enum,
    TypeList<bsltf::MovableAllocTestType,
    TypeListEnd > > > > > > > > > > > >
    BsltfTypesFirstHalf;

/// The second half of the `bsltf` test types that can be the value or error
/// of a `bsl::expected`.
typedef
    TypeList<bsltf::MovableTestType,
    TypeList<bsltf::MoveOnlyAllocTestType,
    TypeList<bsltf::NonAssignableTestType,
    TypeList<bsltf::NonCopyConstructibleTestType,
    TypeList<bsltf::NonDefaultConstructibleTestType,
    TypeList<bsltf::NonEqualComparableTestType,
    TypeList<bsltf::NonOptionalAllocTestType,
    TypeList<bsltf::NonTypicalOverloadsTestType,
    TypeList<bsltf::SimpleTestType,
    TypeList<bsltf::StdAllocTestType<bsl::allocator<int> >,
    TypeList<bsltf::StdAllocTestType<bsltf::StdTestAllocator<int> >,
    TypeList<bsltf::UnionTestType,
    TypeList<bsltf::WellBehavedMoveOnlyAllocTestType,
    TypeListEnd > > > > > > > > > > > > >
    BsltfTypesSecondHalf;

/// All the `bsltf` test types that can be the value or error of a
/// `bsl::expected`.
typedef TypeListConcat<BsltfTypesFirstHalf, BsltfTypesSecondHalf>::Type
                                                                    BsltfTypes;

                  // =======================================
                  // neither type nothrow move constructible
                  // =======================================

/// The `bsltf` test types whose move constructor may throw, in every
/// language mode.
typedef
    TypeList<bsltf::AllocArgumentType<1>,
    TypeList<bsltf::AllocBitwiseMoveableTestType,
    TypeList<bsltf::AllocEmplacableTestType,
    TypeList<bsltf::AllocTestType,
    TypeList<bsltf::ArgumentType<1>,
    TypeList<bsltf::CopyMoveTracker,
    TypeList<bsltf::EmplacableTestType,
    TypeList<bsltf::NonCopyConstructibleTestType,
    TypeList<bsltf::NonOptionalAllocTestType,
    TypeList<bsltf::NonTypicalOverloadsTestType,
    TypeList<bsltf::StdAllocTestType<bsl::allocator<int> >,
    TypeList<bsltf::StdAllocTestType<bsltf::StdTestAllocator<int> >,
    TypeListEnd > > > > > > > > > > > >
    ThrowingMoveTypes;

/// Check at compile time that neither the (template parameter) `VALUE` nor
/// `ERROR` is nothrow move constructible, and, where the language lets
/// `bsl::expected<VALUE, ERROR>` state its constraints (C++20), that it
/// offers no assignment that would need one of them to be: copy and move
/// assignment are deleted, and assignment from a value or an `unexpected` is
/// offered only when the new alternative is nothrow constructible from it.
template <class VALUE, class ERROR>
void checkNeitherNothrowMovable()
{
    BSLMF_ASSERT(!bsl::is_nothrow_move_constructible<VALUE>::value);
    BSLMF_ASSERT(!bsl::is_nothrow_move_constructible<ERROR>::value);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    typedef bsl::expected<VALUE, ERROR> Obj;
    typedef bsl::unexpected<ERROR>      Unexpected;

    BSLMF_ASSERT(!std::is_copy_assignable<Obj>::value);
    BSLMF_ASSERT(!std::is_move_assignable<Obj>::value);

    BSLMF_ASSERT((std::is_assignable<Obj&, const VALUE&>::value ==
                  (std::is_copy_constructible<VALUE>::value &&
                   std::is_copy_assignable<VALUE>::value &&
                   std::is_nothrow_constructible<VALUE,
                                                 const VALUE&>::value)));
    BSLMF_ASSERT((std::is_assignable<Obj&, VALUE>::value ==
                  (std::is_move_constructible<VALUE>::value &&
                   std::is_move_assignable<VALUE>::value &&
                   std::is_nothrow_constructible<VALUE, VALUE>::value)));
    BSLMF_ASSERT((std::is_assignable<Obj&, const Unexpected&>::value ==
                  (std::is_copy_constructible<ERROR>::value &&
                   std::is_copy_assignable<ERROR>::value &&
                   std::is_nothrow_constructible<ERROR,
                                                 const ERROR&>::value)));
    BSLMF_ASSERT((std::is_assignable<Obj&, Unexpected>::value ==
                  (std::is_move_constructible<ERROR>::value &&
                   std::is_move_assignable<ERROR>::value &&
                   std::is_nothrow_constructible<ERROR, ERROR>::value)));
#endif
}

/// This class template, for each type `T` in the (template parameter)
/// `LIST`, checks `bsl::expected<TYPE, T>` and `bsl::expected<T, TYPE>` with
/// `checkNeitherNothrowMovable`, then calls `exerciseAllOperations<TYPE, T>`.
template <class TYPE, class LIST>
struct ExerciseNeitherNothrowMovable;

template <class TYPE>
struct ExerciseNeitherNothrowMovable<TYPE, TypeListEnd> {
    static void run() {}
};

template <class TYPE, class HEAD, class TAIL>
struct ExerciseNeitherNothrowMovable<TYPE, TypeList<HEAD, TAIL> > {
    static void run()
    {
        checkNeitherNothrowMovable<TYPE, HEAD>();
        checkNeitherNothrowMovable<HEAD, TYPE>();
        exerciseAllOperations<TYPE, HEAD>();
        ExerciseNeitherNothrowMovable<TYPE, TAIL>::run();
    }
};

/// Whether a temporary passed to a forwarding-reference parameter is moved.
/// In C++03 a forwarding reference is emulated by a `const T&`, to which a
/// temporary binds as a `const` lvalue, so it is copied.
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
const bool k_TEMPORARY_IS_MOVED = true;
#else
const bool k_TEMPORARY_IS_MOVED = false;
#endif

/// Check that the specified `target` was moved into, and the specified
/// `source` moved from, if the specified `moved` is `true`, and that neither
/// was if `moved` is `false`; report failures at the specified `line`.
template <class TYPE>
void checkForwarded(int         line,
                    const TYPE& target,
                    const TYPE& source,
                    bool        moved)
{
    const bsltf::MoveState::Enum EXP = moved ? bsltf::MoveState::e_MOVED
                                             : bsltf::MoveState::e_NOT_MOVED;

    ASSERTV(line, moved, EXP == target.movedInto());
    ASSERTV(line, moved, EXP == source.movedFrom());
}

/// Check that the specified `target`, created from a temporary, was moved
/// into exactly when `k_TEMPORARY_IS_MOVED`; report failures at the
/// specified `line`.
template <class TYPE>
void checkForwardedTemporary(int line, const TYPE& target)
{
    const bsltf::MoveState::Enum EXP = k_TEMPORARY_IS_MOVED
                                       ? bsltf::MoveState::e_MOVED
                                       : bsltf::MoveState::e_NOT_MOVED;

    ASSERTV(line, EXP == target.movedInto());
}

/// Call each `bsl::expected` operation that takes a forwarding reference with
/// a `TYPE` that is, in turn, a modifiable lvalue, a `const` lvalue, an
/// lvalue passed through `bslmf::MovableRefUtil::move`, and a temporary, and
/// check that the argument is copied, copied, moved, and -- as
/// `k_TEMPORARY_IS_MOVED` says -- moved or copied, respectively.  `TYPE` must
/// be constructible from `int` and report its state through `movedInto` and
/// `movedFrom`, as `bsltf::MovableTestType` does.  Trace each operation if
/// the specified `veryVerbose` is `true`.
template <class TYPE>
void testForwarding(bool veryVerbose)
{
    typedef bsl::expected<TYPE, int>  Obj;
    typedef bsl::expected<int, TYPE>  ErrObj;
    typedef bsl::expected<void, TYPE> VoidObj;

    if (veryVerbose) printf("\t\t`expected(U&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a(mY);                  checkForwarded(L_, a.value(), mY, false);
        Obj b(Y);                   checkForwarded(L_, b.value(), Y,  false);
        Obj c(MoveUtil::move(mX));  checkForwarded(L_, c.value(), X,  true);
        Obj d((TYPE(4)));           checkForwardedTemporary(L_, d.value());
    }

    if (veryVerbose) printf("\t\t`expected(in_place_t, A&&...)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a(bsl::in_place, mY);
        Obj b(bsl::in_place, Y);
        Obj c(bsl::in_place, MoveUtil::move(mX));
        Obj d(bsl::in_place, TYPE(4));

        checkForwarded(L_, a.value(), mY, false);
        checkForwarded(L_, b.value(), Y,  false);
        checkForwarded(L_, c.value(), X,  true);
        checkForwardedTemporary(L_, d.value());
    }

    if (veryVerbose) printf("\t\t`expected(unexpect_t, A&&...)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        ErrObj a(bsl::unexpect, mY);
        ErrObj b(bsl::unexpect, Y);
        ErrObj c(bsl::unexpect, MoveUtil::move(mX));
        ErrObj d(bsl::unexpect, TYPE(4));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }

    if (veryVerbose) printf("\t\t`expected<void, E>(unexpect_t, A&&...)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        VoidObj a(bsl::unexpect, mY);
        VoidObj b(bsl::unexpect, Y);
        VoidObj c(bsl::unexpect, MoveUtil::move(mX));
        VoidObj d(bsl::unexpect, TYPE(4));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }

    if (veryVerbose) printf("\t\t`operator=(U&&)`, value over value\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a;  a = mY;
        Obj b;  b = Y;
        Obj c;  c = MoveUtil::move(mX);
        Obj d;  d = TYPE(4);

        checkForwarded(L_, a.value(), mY, false);
        checkForwarded(L_, b.value(), Y,  false);
        checkForwarded(L_, c.value(), X,  true);
        checkForwardedTemporary(L_, d.value());
    }

    if (veryVerbose) printf("\t\t`operator=(U&&)`, value over error\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a(bsl::unexpect, 0);  a = mY;
        Obj b(bsl::unexpect, 0);  b = Y;
        Obj c(bsl::unexpect, 0);  c = MoveUtil::move(mX);
        Obj d(bsl::unexpect, 0);  d = TYPE(4);

        // When `TYPE` is allocator-aware, or copying it may throw, the value
        // is built in a temporary and moved into place, so that the error can
        // be kept if building it throws.  The value is then moved into even
        // when the argument was copied, so only the arguments are checked,
        // and a temporary argument cannot be.

        ASSERTV(bsltf::MoveState::e_NOT_MOVED == mY.movedFrom());
        ASSERTV(bsltf::MoveState::e_NOT_MOVED ==  Y.movedFrom());
        checkForwarded(L_, c.value(), X,  true);
        ASSERTV(d.has_value());
    }

    if (veryVerbose) printf("\t\t`emplace(A&&...)`\n");
    {
        // `emplace` requires the value to be nothrow constructible from its
        // arguments (in C++20, where the component states its constraints),
        // and the copy constructor of `TYPE` may throw, so it is not offered
        // an lvalue.

        TYPE mX(1);  const TYPE& X = mX;

        Obj c;  c.emplace(MoveUtil::move(mX));
        Obj d;  d.emplace(TYPE(4));

        // When `TYPE` is allocator-aware, `emplace` builds the value in a
        // temporary and moves it into place, so the value is moved into even
        // when a C++03 temporary argument was copied; that argument cannot be
        // checked.

        checkForwarded(L_, c.value(), X,  true);
        ASSERTV(d.has_value());
    }

    if (veryVerbose) printf("\t\t`value_or(U&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        const Obj E(bsl::unexpect, 0);

        const TYPE A = E.value_or(mY);
        const TYPE B = E.value_or(Y);
        const TYPE C = E.value_or(MoveUtil::move(mX));
        const TYPE D = E.value_or(TYPE(4));

        checkForwarded(L_, A, mY, false);
        checkForwarded(L_, B, Y,  false);
        checkForwarded(L_, C, X,  true);
        checkForwardedTemporary(L_, D);
    }

    if (veryVerbose) printf("\t\t`error_or(G&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        const ErrObj V(0);

        const TYPE A = V.error_or(mY);
        const TYPE B = V.error_or(Y);
        const TYPE C = V.error_or(MoveUtil::move(mX));
        const TYPE D = V.error_or(TYPE(4));

        checkForwarded(L_, A, mY, false);
        checkForwarded(L_, B, Y,  false);
        checkForwarded(L_, C, X,  true);
        checkForwardedTemporary(L_, D);
    }

    if (veryVerbose) printf("\t\t`expected<void, E>::error_or(G&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        const VoidObj V;

        const TYPE A = V.error_or(mY);
        const TYPE B = V.error_or(Y);
        const TYPE C = V.error_or(MoveUtil::move(mX));
        const TYPE D = V.error_or(TYPE(4));

        checkForwarded(L_, A, mY, false);
        checkForwarded(L_, B, Y,  false);
        checkForwarded(L_, C, X,  true);
        checkForwardedTemporary(L_, D);
    }

    if (veryVerbose) printf("\t\t`make_unexpected_error<T>(G&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        const ErrObj A = bsl::make_unexpected_error<int>(mY);
        const ErrObj B = bsl::make_unexpected_error<int>(Y);
        const ErrObj C = bsl::make_unexpected_error<int>(MoveUtil::move(mX));
        const ErrObj D = bsl::make_unexpected_error<int>(TYPE(4));

        checkForwarded(L_, A.error(), mY, false);
        checkForwarded(L_, B.error(), Y,  false);
        checkForwarded(L_, C.error(), X,  true);
        checkForwardedTemporary(L_, D.error());
    }
}

/// Call each allocator-extended `bsl::expected` constructor that takes a
/// forwarding reference, as `testForwarding` does.  `TYPE` must be
/// allocator-aware, as `bsltf::MovableAllocTestType` is.  Trace each
/// operation if the specified `veryVerbose` is `true`, and each allocation if
/// the specified `veryVeryVeryVerbose` is `true`.
template <class TYPE>
void testAllocatorExtendedForwarding(bool veryVerbose,
                                     bool veryVeryVeryVerbose)
{
    typedef bsl::expected<TYPE, int> Obj;
    typedef bsl::expected<int, TYPE> ErrObj;

    bslma::TestAllocator ta("forwarding", veryVeryVeryVerbose);
    bsl::allocator<>     alloc(&ta);

    if (veryVerbose) printf("\t\t`expected(allocator_arg_t, alloc, U&&)`\n");
    {
        TYPE mX(1, &ta);  const TYPE& X = mX;
        TYPE mY(2, &ta);  const TYPE  Y(3, &ta);

        Obj a(bsl::allocator_arg, alloc, mY);
        Obj b(bsl::allocator_arg, alloc, Y);
        Obj c(bsl::allocator_arg, alloc, MoveUtil::move(mX));
        Obj d(bsl::allocator_arg, alloc, TYPE(4, &ta));

        checkForwarded(L_, a.value(), mY, false);
        checkForwarded(L_, b.value(), Y,  false);
        checkForwarded(L_, c.value(), X,  true);
        checkForwardedTemporary(L_, d.value());
    }

    if (veryVerbose) printf("\t\t`expected(allocator_arg_t, alloc, in_place_t,"
                            " A&&...)`\n");
    {
        TYPE mX(1, &ta);  const TYPE& X = mX;
        TYPE mY(2, &ta);  const TYPE  Y(3, &ta);

        Obj a(bsl::allocator_arg, alloc, bsl::in_place, mY);
        Obj b(bsl::allocator_arg, alloc, bsl::in_place, Y);
        Obj c(bsl::allocator_arg, alloc, bsl::in_place, MoveUtil::move(mX));
        Obj d(bsl::allocator_arg, alloc, bsl::in_place, TYPE(4, &ta));

        checkForwarded(L_, a.value(), mY, false);
        checkForwarded(L_, b.value(), Y,  false);
        checkForwarded(L_, c.value(), X,  true);
        checkForwardedTemporary(L_, d.value());
    }

    if (veryVerbose) printf("\t\t`expected(allocator_arg_t, alloc, unexpect_t,"
                            " A&&...)`\n");
    {
        TYPE mX(1, &ta);  const TYPE& X = mX;
        TYPE mY(2, &ta);  const TYPE  Y(3, &ta);

        ErrObj a(bsl::allocator_arg, alloc, bsl::unexpect, mY);
        ErrObj b(bsl::allocator_arg, alloc, bsl::unexpect, Y);
        ErrObj c(bsl::allocator_arg,
                 alloc,
                 bsl::unexpect,
                 MoveUtil::move(mX));
        ErrObj d(bsl::allocator_arg, alloc, bsl::unexpect, TYPE(4, &ta));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }
}

}  // close unnamed namespace


int main(int argc, char *argv[])
{
    int test        = argc > 1 ? atoi(argv[1]) : 0;
    int verbose     = argc > 2;
    int veryVerbose = argc > 3;
    (void)veryVerbose;
    int veryVeryVerbose = argc > 4;
    (void)veryVeryVerbose;
    int veryVeryVeryVerbose = argc > 5;
    (void)veryVeryVeryVerbose;

    printf("TEST " __FILE__ " CASE %d\n", test);

    // CONCERN: `BSLS_REVIEW` failures should lead to test failures.
    bsls::ReviewFailureHandlerGuard reviewGuard(&bsls::Review::failByAbort);

    // Install test allocators as the global and default allocators.  Note that
    // -- unlike most BDE test drivers -- we cannot assert that the global
    // allocator is *never* used, because `bad_expected_access` deliberately
    // constructs its contained error from the global allocator (so that the
    // in-flight exception object cannot outlive the allocator that produced
    // it).  We therefore check both allocators only for leaks here, and leave
    // the "no unexpected default-allocator use" checking to case 14, which
    // installs finer-grained monitors around the individual operations.
    bslma::TestAllocator globalAllocator("global", veryVeryVeryVerbose);
    bslma::Default::setGlobalAllocator(&globalAllocator);

    bslma::TestAllocator         defaultAllocator("default",
                                                  veryVeryVeryVerbose);
    bslma::DefaultAllocatorGuard defaultGuard(&defaultAllocator);

    switch (test) { case 0:  // Zero is always the leading case.
      case 26: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE
        //
        // Concerns:
        // 1. The usage examples provided in the component header file compile,
        //    link, and run as shown.
        //
        // Plan:
        // 1. Incorporate the usage examples from the header into the test
        //    driver, remove leading comment characters, and replace `assert`
        //    with `ASSERT`.  (C-1)
        //
        // Testing:
        //   USAGE EXAMPLE
        // --------------------------------------------------------------------

        if (verbose) printf("\nUSAGE EXAMPLE"
                            "\n=============\n");

        bsl::expected<bsl::string, int> success = func(true);
        bsl::expected<bsl::string, int> failure = func(false);
        ASSERT(success.has_value());
        ASSERT(!failure.has_value());

        example1();
        example2();
        demonstrateExpectedWithLifecycleTracking(verbose);
        demonstrateExpectedWithBslmaLifecycleTracking(verbose,
                                                      veryVeryVeryVerbose);
      } break;
      case 25: {
        // --------------------------------------------------------------------
        // CONCERN: EXPLICIT INSTANTIATION COMPILES
        //
        // Concerns:
        // 1. Explicitly instantiating `bsl::expected` compiles, whether the
        //    value and error types are allocator-aware or not, and when the
        //    value type is `void`.  An explicit instantiation instantiates
        //    every non-template member, including allocator-extended
        //    constructors that cannot be called.
        //
        // Plan:
        // 1. At namespace scope, explicitly instantiate `bsl::expected` with
        //    `int` and `bsl::string` in each position, and with a `void`
        //    value type.  This case runs only to report that they compiled.
        //    (C-1)
        //
        // Testing:
        //   CONCERN: EXPLICIT INSTANTIATION COMPILES
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: EXPLICIT INSTANTIATION COMPILES"
                            "\n========================================\n");

        // The explicit instantiations, above `main`, are the test.
      } break;
      case 24: {
        // --------------------------------------------------------------------
        // CONCERN: FORWARDING-REFERENCE ARGUMENTS ARE COPIED OR MOVED
        //
        // Concerns:
        // 1. An operation that takes a forwarding reference copies an lvalue
        //    argument, `const` or not.
        // 2. It moves an argument passed through
        //    `bslmf::MovableRefUtil::move`, in C++03 as well as in C++11 and
        //    later.
        // 3. It moves a temporary argument in C++11 and later, and copies it
        //    in C++03, where the forwarding reference is emulated by a
        //    `const T&`.
        // 4. Concerns 1..3 hold for allocator-aware and non-allocator-aware
        //    types alike, and for the allocator-extended constructors.
        //
        // Plan:
        // 1. For `T` each of `bsltf::MovableTestType` and
        //    `bsltf::MovableAllocTestType`, call each operation that takes a
        //    forwarding reference with a modifiable lvalue, a `const` lvalue,
        //    a moved lvalue, and a temporary `T`.  Check, through `movedInto`
        //    and `movedFrom`, whether the argument was copied or moved.
        //    (C-1..4)
        //
        // 2. For `bsltf::MovableAllocTestType`, do the same for the
        //    allocator-extended constructors.  (C-1..4)
        //
        // Testing:
        //   CONCERN: FORWARDING-REFERENCE ARGUMENTS ARE COPIED OR MOVED
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: FORWARDING-REFERENCE ARGUMENTS ARE"
                            " COPIED OR MOVED"
                            "\n==========================================="
                            "================\n");

        if (veryVerbose) printf("\t`bsltf::MovableTestType`\n");
        testForwarding<bsltf::MovableTestType>(veryVerbose);

        if (veryVerbose) printf("\t`bsltf::MovableAllocTestType`\n");
        testForwarding<bsltf::MovableAllocTestType>(veryVerbose);
        testAllocatorExtendedForwarding<bsltf::MovableAllocTestType>(
                                                         veryVerbose,
                                                         veryVeryVeryVerbose);
      } break;
      case 23: {
        // --------------------------------------------------------------------
        // CONCERN: NEITHER TYPE IS NOTHROW MOVE CONSTRUCTIBLE
        //
        // Concerns:
        // 1. When neither the value type nor the error type is nothrow move
        //    constructible, copy and move assignment are deleted: neither
        //    alternative could be restored if constructing the other threw.
        // 2. Assignment from a value or an `unexpected` is then offered only
        //    when the new alternative is nothrow constructible from it and
        //    not allocator-aware: an allocator-aware alternative is built
        //    with an allocator, which can throw even when its plain
        //    constructor cannot.
        // 3. Every other operation compiles and works as usual.
        //
        // Plan:
        // 1. For each `bsltf` test type `T` whose move may throw, and for `U`
        //    each of `bsltf::ArgumentType<1>` and `bsltf::AllocTestType`,
        //    whose moves may also throw, check `expected<U, T>` and
        //    `expected<T, U>` at compile time with the standard traits.
        //    The checks of the assignments need C++20, where the component
        //    states its constraints; see {Pre-C++20 Differences} in the
        //    header.
        //    As a control, check that the assignments exist when the error is
        //    `int`.  (C-1..2)
        //
        // 2. For each such pair call `exerciseAllOperations<U, T>`, which
        //    exercises both orientations.  Its gates mirror the constraints,
        //    so it calls every operation the pair supports.  (C-3)
        //
        // 3. In C++20, check that assignment from an `int` or an
        //    `unexpected<int>` is withheld when the new alternative is
        //    allocator-aware and `noexcept`-constructible from `int` without
        //    an allocator, and offered when the other type's move cannot
        //    throw.  (C-2)
        //
        // Note that `swap` is withheld here too, as the standard requires;
        // case 8 checks its constraint.
        //
        // Testing:
        //   CONCERN: NEITHER TYPE IS NOTHROW MOVE CONSTRUCTIBLE
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: NEITHER TYPE IS NOTHROW MOVE"
                            " CONSTRUCTIBLE"
                            "\n====================================="
                            "==============\n");

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        // C-2: an allocator-aware alternative is built with an allocator,
        // which can throw even if its plain constructor from the argument is
        // `noexcept`.  So that noexcept-ness does not make an assignment
        // safe: one of the two moves must be nothrow, or a failed build could
        // not be rolled back.  Before C++20 the copy assignment, declared
        // unconditionally, accepts the argument through a conversion, so the
        // traits cannot tell.
        {
            typedef AllocNothrowFromInt A;

            ASSERT(!(std::is_assignable<bsl::expected<A, ThrowingValue>&,
                                        int>::value));
            ASSERT( (std::is_assignable<bsl::expected<A, int>&,
                                        int>::value));
            ASSERT(!(std::is_assignable<bsl::expected<ThrowingValue, A>&,
                                        bsl::unexpected<int> >::value));
            ASSERT( (std::is_assignable<bsl::expected<int, A>&,
                                        bsl::unexpected<int> >::value));
        }
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        // Control: with a nothrow move constructible error, the same value
        // type is assignable.
        {
            typedef bsl::expected<bsltf::AllocTestType, int> Control;

            BSLMF_ASSERT(std::is_copy_assignable<Control>::value);
            BSLMF_ASSERT(std::is_move_assignable<Control>::value);
        }
#endif

        // Each expansion over `ThrowingMoveTypes` compiles in its own slice.

//@bdetdsplit CODE SLICING BEGIN
        ExerciseNeitherNothrowMovable<bsltf::ArgumentType<1>,
                                      ThrowingMoveTypes>::run();
//@bdetdsplit CODE SLICING BREAK
        ExerciseNeitherNothrowMovable<bsltf::AllocTestType,
                                      ThrowingMoveTypes>::run();
//@bdetdsplit CODE SLICING END
      } break;
      case 22: {
        // --------------------------------------------------------------------
        // CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TYPE
        //
        // Concerns:
        // 1. Every public member of `expected<t_VALUE, t_ERROR>`, and every
        //    free function that operates on it, compiles and behaves as
        //    documented with each `bsltf` test type in either role, including
        //    the awkward ones: types that allocate, that are only movable or
        //    cannot be moved at all, that are not assignable or swappable,
        //    that cannot be default constructed or compared, and that
        //    overload unusual operators.
        // 2. That holds whether the other type is trivial (`int`),
        //    allocator-aware (`bsl::string`), or, for the value, `void`.
        // 3. The allocator-extended constructors and `make_unexpected_error`
        //    use the supplied allocator.
        // 4. An operation the value or error type cannot support is simply
        //    not offered, rather than failing to compile when the class is
        //    instantiated.
        // 5. Concerns 1..3 hold for the `initializer_list` overloads of the
        //    constructors and `emplace`, and for `rebind`, in each of the four
        //    combinations of allocator-aware and non-allocator-aware value
        //    and error types, and for a `void` value type.
        // 6. As in the standard, the value type may be cv-qualified, and may
        //    be cv-qualified `void`.
        // 7. Payloads that take their allocator after a leading
        //    `bsl::allocator_arg_t` receive the supplied allocator; an
        //    allocator-aware immovable payload can be built with one; and a
        //    non-allocator-aware move-only payload can be moved, assigned, and
        //    swapped.  The `bsltf` types cover none of these.
        //
        // Plan:
        // 1. For each `bsltf` test type `T`, and for `U` each of `int` and
        //    `bsl::string`, call `exerciseAllOperations<U, T>`.  It exercises
        //    `expected<U, T>` and `expected<T, U>`, calling every public
        //    member and free function that the types support, and checks
        //    that each object ends in the state it should.  It checks the
        //    allocator of each object made with an allocator-extended
        //    constructor.  (C-1..4)
        //
        // 2. For each `bsltf` test type `T`, call
        //    `exerciseAllOperations<void, T>`, which exercises
        //    `expected<void, T>`.  (C-1..4)
        //
        // 3. No `bsltf` type can be built from an `initializer_list`, so
        //    exercise those overloads with `NothrowInitListType` and its
        //    allocator-aware counterpart `AllocInitListType`, paired with
        //    `int` and `bsl::string` in each role and with a `void` value.
        //    Check `rebind` for the same four combinations.  (C-5)
        //
        // 4. Construct, copy, observe, and compare `expected` objects whose
        //    value type is cv-qualified, and whose value type is cv-qualified
        //    `void`.  (C-6)
        //    Then move a `const` value whose mutable move differs from its
        //    `const` copy, and copy a `volatile` value whose `volatile` copy
        //    differs from its plain one, and check that each is read with
        //    its qualification, by the constructors and by `value_or`.
        //    (C-6)
        //
        // 5. Build nested `bsl::expected` payloads, which take a leading
        //    allocator, with an allocator in each position, and move them;
        //    build `AllocImmovable` with an allocator in each position; and
        //    move, move-assign, and swap `MoveOnlyError` as a value and as an
        //    error.  (C-7)
        //
        // Note that pairing two `bsltf` types adds little.  Each member
        // treats the value type and the error type independently, except
        // that the assignments and `swap` also need one of the two to be
        // nothrow move constructible.  `int` and `bsl::string` both are
        // (except `bsl::string` in C++03); case 23 covers the pairs where
        // neither is.
        //
        // Testing:
        //   CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TYPE
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: EVERY OPERATION WORKS FOR EVERY"
                            " `bsltf` TYPE"
                            "\n========================================"
                            "=============\n");

        // The expansions over the `bsltf` types are compiled in separate
        // slices: together they exceed the memory of some build machines.
        // The `bsl::string` partner, the costliest, is split in two.

//@bdetdsplit CODE SLICING BEGIN
        ExercisePairsWith<int,         BsltfTypes>::run();
//@bdetdsplit CODE SLICING BREAK
        ExercisePairsWith<bsl::string, BsltfTypesFirstHalf>::run();
//@bdetdsplit CODE SLICING BREAK
        ExercisePairsWith<bsl::string, BsltfTypesSecondHalf>::run();
//@bdetdsplit CODE SLICING BREAK
        ExercisePairsWith<void,        BsltfTypes>::run();

        // C-5: the four allocator-awareness combinations, and `void`.

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        if (verbose) printf("\t`initializer_list` overloads\n");

        exerciseValueInitList<NothrowInitListType, int>();
        exerciseValueInitList<AllocInitListType,   int>();
        exerciseValueInitList<NothrowInitListType, bsl::string>();
        exerciseValueInitList<AllocInitListType,   bsl::string>();

        exerciseErrorInitList<int,         NothrowInitListType>();
        exerciseErrorInitList<bsl::string, NothrowInitListType>();
        exerciseErrorInitList<int,         AllocInitListType>();
        exerciseErrorInitList<bsl::string, AllocInitListType>();
        exerciseErrorInitList<void,        NothrowInitListType>();
        exerciseErrorInitList<void,        AllocInitListType>();
#endif

        checkRebind<int,         int>();
        checkRebind<bsl::string, int>();
        checkRebind<int,         bsl::string>();
        checkRebind<bsl::string, bsl::string>();
        checkRebind<void,        int>();
        checkRebind<void,        bsl::string>();

        // C-6: cv-qualified value types.

        if (verbose) printf("\tcv-qualified value types\n");

        testCvValueType<const int>(1, 2);
        testCvValueType<volatile int>(1, 2);
        testCvValueType<const volatile int>(1, 2);
        testCvValueType<const bsl::string>(bsl::string("one"),
                                           bsl::string("two"));
        testCvVoidValueType<const void>();
        testCvVoidValueType<volatile void>();
        testCvSourceQualification();

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
        // C-7: payload categories the `bsltf` types do not cover.

        if (verbose) printf("\tother payload categories\n");

        testOtherPayloadCategories();
#endif
//@bdetdsplit CODE SLICING END
      } break;
      case 21: {
        // --------------------------------------------------------------------
        // bsl::make_unexpected_error<T>(...)
        //
        // Concerns:
        // 1. `make_unexpected_error<t_EXPECTED_TYPE>(error)` returns an
        //    `expected<t_EXPECTED_TYPE, E>` object in the error state, `E`
        //    being the decayed type of `error`, holding a copy (or move) of
        //    `error`.  `t_EXPECTED_TYPE` cannot be deduced and must be
        //    supplied explicitly; `E` is deduced.
        // 2. That call works as the operand of a `return` statement whose
        //    function returns a compatible `bsl::expected`.
        // 3. `make_unexpected_error<t_EXPECTED_TYPE>(bsl::allocator_arg,
        //    allocator, error)` behaves identically, except that the
        //    contained error value, and hence the resulting `expected`
        //    object, is constructed using the specified `allocator`.
        // 4. The allocator supplied to the allocator-extended overload
        //    propagates to the caller of a function that returns the
        //    resulting `bsl::expected`: it is the one observed on the
        //    returned object, and it is the one that particular call used,
        //    not the default allocator and not some other call's allocator.
        // 5. Unlike converting a `bsl::unexpected` into an `expected`, which
        //    always uses the default allocator, `make_unexpected_error` builds
        //    the `expected` object directly, with no intervening conversion,
        //    so there is no separate default-allocator-using step to lose the
        //    allocator to.
        // 6. The deduced error type is the decayed type of the argument: a
        //    string literal gives `const char *`, and an argument passed
        //    through `bslmf::MovableRefUtil::move` gives the moved type, not
        //    a `bslmf::MovableRef` (which C++03 would otherwise deduce).
        // 7. With an explicit error type, the error is built directly from
        //    the argument, so the allocator-extended form takes no memory
        //    from the default allocator, even when the argument has a
        //    different type.
        // 8. With an explicit error type, an argument of that very type is
        //    accepted as a `const` or non-`const` lvalue or rvalue.
        //
        // Plan:
        // 1. Call `make_unexpected_error<int>(error)` and verify the resulting
        //    `expected<int, int>`'s state and value.  (C-1)
        // 2. Call a helper function that returns a `bsl::expected<int, int>`
        //    via `return make_unexpected_error<int>(...)` and verify the error
        //    survives the return.  (C-2)
        // 3. Call `make_unexpected_error<int>(bsl::allocator_arg, allocator,
        //    error)` with an allocator-aware `bsl::string` error type and a
        //    `bslma::TestAllocator` distinct from the installed default and
        //    global allocators; verify `get_allocator` on the resulting
        //    `bsl::expected` and its contained error reports that test
        //    allocator, not the default one.  (C-3, C-5)
        // 4. Call a helper function that returns a `bsl::expected<int,
        //    bsl::string>` via `return make_unexpected_error<int>(bsl::
        //    allocator_arg, allocator, ...)`, passing two different test
        //    allocators, and verify each returned object's error carries
        //    the allocator that was passed to that particular call.  (C-4)
        // 5. Check the type of the result of `make_unexpected_error<int>`
        //    given a string literal and a moved `bsl::string`.  (C-6)
        // 6. Call `make_unexpected_error<int, bsl::string>` with an allocator
        //    and a string literal too long for the short-string buffer, under
        //    a monitor of the default allocator.  (C-7)
        // 7. Call `make_unexpected_error<int, bsl::string>`, with and without
        //    an allocator, on `const` and non-`const` `bsl::string` lvalues
        //    and rvalues.  (C-8)
        //
        // Testing:
        //   bsl::make_unexpected_error<T>(error)
        //   bsl::make_unexpected_error<T>(bsl::allocator_arg, alloc, error)
        // --------------------------------------------------------------------

        if (verbose) printf("\nbsl::make_unexpected_error<T>(...)"
                            "\n==================================\n");

        if (verbose) printf("\tmake_unexpected_error<T>(error)\n");
        {
            bsl::expected<int, int> e = bsl::make_unexpected_error<int>(13);
            ASSERT(!e.has_value());
            ASSERT(13 == e.error());

            bsl::expected<int, int> viaReturn =
                                            expectedViaMakeUnexpected(7);
            ASSERT(!viaReturn.has_value());
            ASSERT(7 == viaReturn.error());
        }

        if (verbose) printf(
                       "\tmake_unexpected_error<T>(bsl::allocator_arg, alloc, "
                       "error)\n");
        {
            bslma::TestAllocator ta1("ta1", veryVeryVeryVerbose);
            bslma::TestAllocator ta2("ta2", veryVeryVeryVerbose);

            // C-3, C-5: the resulting `expected`, not only its contained
            // error, reports `ta1` -- not the default allocator -- because
            // `make_unexpected_error` builds it directly rather than
            // converting a `bsl::unexpected` into it.
            bsl::string expectedText("expected-a");
            bsl::expected<int, bsl::string> e =
                                bsl::make_unexpected_error<int>(
                                    bsl::allocator_arg, &ta1, expectedText);
            ASSERT(!e.has_value());
            ASSERT("expected-a" == e.error());
            ASSERTV((void *)e.get_allocator().mechanism(),
                    &ta1 == e.get_allocator().mechanism());
            ASSERTV((void *)e.error().get_allocator().mechanism(),
                    &ta1 == e.error().get_allocator().mechanism());
            ASSERT(&defaultAllocator != e.get_allocator().mechanism());

            // C-4: the allocator supplied to `make_unexpected_error`
            // propagates to the caller of a function that returns the
            // `bsl::expected` it produces, and is the one supplied to that
            // particular call -- not the default allocator, and not the
            // other call's allocator.
            bsl::expected<int, bsl::string> viaReturn1 =
                        expectedViaMakeUnexpectedA("via-return-1", &ta1);
            ASSERTV((void *)viaReturn1.error().get_allocator().mechanism(),
                    &ta1 == viaReturn1.error().get_allocator().mechanism());

            bsl::expected<int, bsl::string> viaReturn2 =
                        expectedViaMakeUnexpectedA("via-return-2", &ta2);
            ASSERTV((void *)viaReturn2.error().get_allocator().mechanism(),
                    &ta2 == viaReturn2.error().get_allocator().mechanism());
        }

        if (verbose) printf("\texplicit error type\n");
        {
            // C-7
            const char *const LONG = "an error message too long for the "
                                     "short-string buffer";

            bslma::TestAllocator        ta("supplied", veryVeryVeryVerbose);
            bslma::TestAllocatorMonitor dam(&defaultAllocator);

            const bsl::expected<int, bsl::string> E =
                                bsl::make_unexpected_error<int, bsl::string>(
                                                            bsl::allocator_arg,
                                                            &ta,
                                                            LONG);
            ASSERT(!E.has_value());
            ASSERT(LONG == E.error());
            ASSERT(&ta == E.error().get_allocator().mechanism());
            ASSERTV(defaultAllocator.numBlocksTotal(), dam.isTotalSame());

            const bsl::expected<int, bsl::string> F =
                         bsl::make_unexpected_error<int, bsl::string>(LONG);
            ASSERT(!F.has_value());
            ASSERT(LONG == F.error());

            // C-8: an argument of the error type itself, as a `const` and
            // non-`const` lvalue and rvalue, with and without an allocator.
            typedef bsl::expected<int, bsl::string> Obj;

            bsl::string       mText(LONG, &ta);
            const bsl::string TEXT(LONG, &ta);

            const Obj G = bsl::make_unexpected_error<int, bsl::string>(mText);
            ASSERT(LONG == G.error());
            const Obj H = bsl::make_unexpected_error<int, bsl::string>(TEXT);
            ASSERT(LONG == H.error());

            const Obj I = bsl::make_unexpected_error<int, bsl::string>(
                                                            bsl::allocator_arg,
                                                            &ta,
                                                            mText);
            ASSERT(LONG == I.error());
            ASSERT(&ta == I.get_allocator().mechanism());
            const Obj J = bsl::make_unexpected_error<int, bsl::string>(
                                                            bsl::allocator_arg,
                                                            &ta,
                                                            TEXT);
            ASSERT(LONG == J.error());
            ASSERT(&ta == J.get_allocator().mechanism());
            ASSERT(LONG == mText);

            bsl::string mMoved(LONG, &ta);
            const Obj   K = bsl::make_unexpected_error<int, bsl::string>(
                                                            bsl::allocator_arg,
                                                            &ta,
                                                            MoveUtil::move(
                                                                     mMoved));
            ASSERT(LONG == K.error());
            ASSERT(&ta == K.get_allocator().mechanism());

            const Obj L = bsl::make_unexpected_error<int, bsl::string>(
                                                     bsl::string("rvalue"));
            ASSERT("rvalue" == L.error());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
            const Obj M = bsl::make_unexpected_error<int, bsl::string>(
                                                            bsl::allocator_arg,
                                                            &ta,
                                                            std::move(TEXT));
            ASSERT(LONG == M.error());
            ASSERT(&ta == M.get_allocator().mechanism());
#endif
        }

        if (verbose) printf("\tdeduced error type\n");
        {
            // C-6
            bsl::string text("moved");

            ASSERT((isSameType<bsl::expected<int, const char *> >(
                                    bsl::make_unexpected_error<int>("text"))));
            ASSERT((isSameType<bsl::expected<int, bsl::string> >(
                      bsl::make_unexpected_error<int>(MoveUtil::move(text)))));
        }
      } break;
      case 20: {
        // --------------------------------------------------------------------
        // CONCERN: `constexpr` USABILITY
        //
        // Concerns:
        // 1. A `bsl::expected` whose alternatives are not allocator-aware is a
        //    literal type: every operation the standard makes `constexpr` can
        //    be evaluated at compile time here too.
        // 2. The allocator-aware specializations are not, and are not required
        //    to be.
        // 3. Both `constexpr` usability and conditional triviality need C++20
        //    -- `std::construct_at` is the only spelling of the storage
        //    initialization that works during constant evaluation, and P0848
        //    is the only way to make the special members conditionally
        //    trivial -- so before C++20 there is nothing here to test.
        // 4. A `const` value type can be emplaced, copied, and replaced
        //    during constant evaluation, though each changes the lifetime of
        //    the value in place.
        //
        // Plan:
        // 1. Perform each such operation in the initializer of a `constexpr`
        //    variable or in a `BSLMF_ASSERT`, which forces constant
        //    evaluation.  (C-1..2)
        // 2. Emplace, copy, and replace a `const int` and a `const` type with
        //    a user-provided copy constructor inside a `constexpr` lambda.
        //    (C-4)
        //
        // Testing:
        //   CONCERN: `constexpr` USABILITY
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: `constexpr` USABILITY"
                            "\n==============================\n");

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS) &&                        \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP20_BASELINE_LIBRARY) &&               \
    defined(BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES)

        // Note that every check in this case is a `static_assert`: it has
        // already been evaluated by the time the test driver runs.  Running
        // the case merely reports that the assertions were compiled.

        if (verbose) printf("\tconstruction and observers\n");
        {
            typedef bsl::expected<int, long> Obj;

            static_assert(Obj().has_value());
            static_assert(*Obj() == 0);
            static_assert(Obj(42).has_value());
            static_assert(*Obj(42) == 42);
            static_assert(static_cast<bool>(Obj(42)));
            static_assert(Obj(bsl::in_place, 7).value() == 7);
            static_assert(!Obj(bsl::unexpect, 3L).has_value());
            static_assert(Obj(bsl::unexpect, 3L).error() == 3L);
            static_assert(!static_cast<bool>(Obj(bsl::unexpect, 3L)));
            static_assert(Obj(bsl::unexpected<long>(3L)).error() == 3L);

            static_assert(Obj(42).value_or(9) == 42);
            static_assert(Obj(bsl::unexpect, 3L).value_or(9) == 9);
            static_assert(Obj(42).error_or(9L) == 9L);
            static_assert(Obj(bsl::unexpect, 3L).error_or(9L) == 3L);

            // `operator->` on a class type
            struct Point { int d_x; int d_y; };
            constexpr bsl::expected<Point, int> p(bsl::in_place, Point{1, 2});
            static_assert(p->d_x == 1);
            static_assert((*p).d_y == 2);
        }

        if (verbose) printf("\tcopy, move, and converting construction\n");
        {
            typedef bsl::expected<int, long> Obj;

            constexpr Obj        value(42);
            constexpr Obj        error(bsl::unexpect, 3L);
            static_assert(Obj(value).value() == 42);
            static_assert(Obj(error).error() == 3L);
            static_assert(Obj(Obj(42)).value() == 42);

            static_assert(bsl::expected<long, long>(value).value() == 42L);
            static_assert(bsl::expected<long, long>(error).error() == 3L);
        }

        if (verbose) printf("\tassignment, `emplace`, and `swap`\n");
        {
            // A single `constexpr` function exercising every mutating
            // operation; if any of them were not `constexpr`, this would not
            // compile.
            constexpr auto exercise = []() -> long {
                bsl::expected<int, long> e(1);
                e = 5;                                   // same state
                long sum = *e;

                e = bsl::unexpected<long>(9L);           // value -> error
                sum += e.error();

                e = bsl::unexpected<long>(10L);          // same state
                sum += e.error();

                e.emplace(4);                            // error -> value
                sum += *e;

                bsl::expected<int, long> f(bsl::unexpect, 100L);
                e.swap(f);                               // value <-> error
                sum += e.error() + *f;

                swap(e, f);                              // and back
                sum += *e + f.error();

                bsl::expected<int, long> g(7);
                g = e;                                   // copy assignment
                sum += *g;

                bsl::expected<int, long> h(bsl::unexpect, 1L);
                h = bsl::expected<int, long>(8);         // move assignment
                sum += *h;

                return sum;
            };
            static_assert(exercise() == 5 + 9 + 10 + 4 + 100 + 4 + 4 + 100 +
                                        4 + 8);
        }

        if (verbose) printf("\tcomparison operators\n");
        {
            typedef bsl::expected<int, long> Obj;

            static_assert(Obj(1) == Obj(1));
            static_assert(Obj(1) != Obj(2));
            static_assert(Obj(1) != Obj(bsl::unexpect, 1L));
            static_assert(Obj(bsl::unexpect, 1L) == Obj(bsl::unexpect, 1L));
            static_assert(Obj(1) == 1);
            static_assert(1 == Obj(1));
            static_assert(Obj(1) != 2);
            static_assert(Obj(bsl::unexpect, 1L) == bsl::unexpected<long>(1L));
            static_assert(bsl::unexpected<long>(1L) == Obj(bsl::unexpect, 1L));
            static_assert(Obj(1) != bsl::unexpected<long>(1L));

            // heterogeneous
            static_assert(Obj(1) == bsl::expected<short, int>(
                                                     static_cast<short>(1)));
        }

        if (verbose) printf("\tmonadic operations\n");
        {
            constexpr auto twice = [](int v) {
                return bsl::expected<int, long>(v * 2);
            };
            constexpr auto triple = [](int v) { return v * 3; };
            constexpr auto negate = [](long e) { return -e; };
            constexpr auto rescue = [](long) {
                return bsl::expected<int, long>(0);
            };

            static_assert(bsl::expected<int, long>(4)
                                                .and_then(twice).value() == 8);
            static_assert(bsl::expected<int, long>(bsl::unexpect, 1L)
                                               .and_then(twice).error() == 1L);
            static_assert(bsl::expected<int, long>(4)
                                             .transform(triple).value() == 12);
            static_assert(bsl::expected<int, long>(bsl::unexpect, 5L)
                                      .transform_error(negate).error() == -5L);
            static_assert(bsl::expected<int, long>(bsl::unexpect, 5L)
                                                .or_else(rescue).value() == 0);
        }

        if (verbose) printf("\tcv-qualified value type\n");
        {
            // A `const` value can be emplaced, copied, and replaced during
            // constant evaluation.  `CopyCounting` has a user-provided copy
            // constructor, so its copies are not trivial.
            struct CopyCounting {
                int d_value;
                int d_copies;

                constexpr explicit CopyCounting(int value) noexcept
                : d_value(value), d_copies(0) {}

                constexpr CopyCounting(const CopyCounting& original)
                : d_value(original.d_value), d_copies(original.d_copies + 1)
                {
                }
            };

            constexpr auto exerciseInt = []() -> int {
                bsl::expected<const int, int> x(bsl::unexpect, 8);
                x.emplace(7);
                int sum = *x;
                x.emplace(9);
                sum += *x;
                const bsl::expected<const int, int> y(x);
                sum += *y;
                x = bsl::unexpected<int>(100);
                return sum + x.error();
            };
            static_assert(exerciseInt() == 7 + 9 + 9 + 100);

            constexpr auto exerciseCopying = []() -> int {
                typedef bsl::expected<const CopyCounting, int> Obj;

                Obj x(bsl::unexpect, 8);
                x.emplace(3);
                const Obj y(x);
                return y->d_value * 10 + y->d_copies;
            };
            static_assert(exerciseCopying() == 31);
        }

        if (verbose) printf("\t`void` specialization\n");
        {
            typedef bsl::expected<void, int> Obj;

            static_assert(Obj().has_value());
            static_assert(static_cast<bool>(Obj()));
            static_assert(Obj(bsl::in_place).has_value());
            static_assert(!Obj(bsl::unexpect, 4).has_value());
            static_assert(Obj(bsl::unexpect, 4).error() == 4);
            static_assert(Obj(bsl::unexpect, 4).error_or(9) == 4);
            static_assert(Obj().error_or(9) == 9);
            static_assert(Obj() == Obj());
            static_assert(Obj() != Obj(bsl::unexpect, 4));
            static_assert(Obj(bsl::unexpect, 4) == bsl::unexpected<int>(4));

            constexpr auto exercise = []() -> int {
                Obj e;
                int sum = e.has_value() ? 1 : 0;
                e = bsl::unexpected<int>(10);
                sum += e.error();
                e.emplace();
                sum += e.has_value() ? 100 : 0;
                *e;              // `e` holds the value: the precondition holds
                Obj f(bsl::unexpect, 1000);
                e.swap(f);
                sum += e.error();
                f.value();       // `f` now holds the value: does not throw
                return sum;
            };
            static_assert(exercise() == 1 + 10 + 100 + 1000);
        }

        if (verbose) printf("\t`bsl::unexpected`\n");
        {
            static_assert(bsl::unexpected<int>(3).error() == 3);
            static_assert(bsl::unexpected<int>(bsl::in_place, 3).error() == 3);
            static_assert(bsl::unexpected<int>(
                                       bsl::unexpected<int>(3)).error() == 3);
            static_assert(bsl::unexpected<int>(3) == bsl::unexpected<int>(3));
            static_assert(bsl::unexpected<int>(3) != bsl::unexpected<int>(4));

            constexpr auto exercise = []() -> int {
                bsl::unexpected<int> a(1), b(2);
                a.swap(b);
                bsl::unexpected<int> c(0);
                c = a;
                return c.error() * 10 + b.error();
            };
            static_assert(exercise() == 21);
        }

        if (verbose) printf("\ttriviality\n");
        {
            typedef bsl::expected<int, long> Trivial;

            static_assert(std::is_trivially_destructible<Trivial>::value);
            static_assert(
                       std::is_trivially_copy_constructible<Trivial>::value);
            static_assert(
                       std::is_trivially_move_constructible<Trivial>::value);
            static_assert(std::is_trivially_destructible<
                                                bsl::expected<void,
                                                              int> >::value);
            static_assert(std::is_trivially_copy_constructible<
                                                bsl::expected<void,
                                                              int> >::value);
            static_assert(std::is_trivially_move_constructible<
                                                bsl::expected<void,
                                                              int> >::value);
            static_assert(!std::is_trivially_copy_constructible<
                          bsl::expected<void, LifecycleTracker> >::value);
            static_assert(!std::is_trivially_move_constructible<
                          bsl::expected<void, LifecycleTracker> >::value);

            // A non-trivially-destructible alternative makes `expected`
            // non-trivially-destructible, but still usable at compile time.
            static_assert(!std::is_trivially_destructible<
                                      bsl::expected<bsl::vector<int>,
                                                                int> >::value);

            // C-2: an allocator-aware instantiation is not a literal type.
            static_assert(!std::is_trivially_destructible<
                                        bsl::expected<bsl::string,
                                                      int> >::value);
        }
#else
        if (verbose) printf("\tnot available before C++20\n");
#endif
      } break;
      case 19: {
        // --------------------------------------------------------------------
        // NEGATIVE TESTING
        //
        // Concerns:
        // 1. `error()` on an `expected` that holds a value, and `operator*` or
        //    `operator->` on one that holds an error, are precondition
        //    violations detected by `BSLS_ASSERT`.
        // 2. Swapping allocator-aware objects with unequal allocators is a
        //    precondition violation detected by `BSLS_ASSERT`.
        //
        // Plan:
        // 1. Use the `BSLS_ASSERTTEST_*` macros to verify that each narrow-
        //    contract accessor fails when called outside its contract and
        //    passes when called inside it.  (C-1)
        // 2. Swap allocator-aware objects, `void` value type too, with
        //    unequal and with equal allocators.  (C-2)
        //
        // Testing:
        //   NEGATIVE TESTING
        // --------------------------------------------------------------------

        if (verbose) printf("\nNEGATIVE TESTING"
                            "\n================\n");

        bsls::AssertTestHandlerGuard hG;

        if (verbose) printf("\t`swap` with unequal allocators\n");
        {
            // C-2
            bslma::TestAllocator ta1("swap1", veryVeryVeryVerbose);
            bslma::TestAllocator ta2("swap2", veryVeryVeryVerbose);

            typedef bsl::expected<bsl::string, int>  Obj;
            typedef bsl::expected<void, bsl::string> VoidObj;

            Obj mA(bsl::allocator_arg, &ta1, bsl::in_place, "a");
            Obj mB(bsl::allocator_arg, &ta2, bsl::in_place, "b");
            Obj mC(bsl::allocator_arg, &ta1, bsl::unexpect, 3);

            ASSERT_FAIL(mA.swap(mB));
            ASSERT_PASS(mA.swap(mC));

            VoidObj mX(bsl::allocator_arg, &ta1, bsl::unexpect, "x");
            VoidObj mY(bsl::allocator_arg, &ta2, bsl::unexpect, "y");
            VoidObj mZ(bsl::allocator_arg, &ta1);

            ASSERT_FAIL(mX.swap(mY));
            ASSERT_PASS(mX.swap(mZ));
        }

        if (verbose) printf("\t`error()` on an engaged `expected`\n");
        {
            // non-allocator-aware
            bsl::expected<int, int>       mV(42);
            const bsl::expected<int, int> V(42);
            bsl::expected<int, int>       mE(bsl::unexpect, 7);
            const bsl::expected<int, int> E(bsl::unexpect, 7);

            ASSERT_OPT_FAIL((void)mV.error());
            ASSERT_OPT_FAIL((void)V.error());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT_OPT_FAIL((void)MoveUtil::move(mV).error());
            ASSERT_OPT_FAIL((void)MoveUtil::move(V).error());
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

            ASSERT_OPT_PASS((void)mE.error());
            ASSERT_OPT_PASS((void)E.error());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT_OPT_PASS((void)MoveUtil::move(mE).error());
            ASSERT_OPT_PASS((void)MoveUtil::move(E).error());
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }
        {
            // allocator-aware
            typedef bsl::expected<bsl::string, bsl::string> Obj;

            Obj       mV(bsl::in_place, "value");
            const Obj V(bsl::in_place, "value");
            Obj       mE(bsl::unexpect, "error");
            const Obj E(bsl::unexpect, "error");

            ASSERT_OPT_FAIL((void)mV.error());
            ASSERT_OPT_FAIL((void)V.error());
            ASSERT_OPT_PASS((void)mE.error());
            ASSERT_OPT_PASS((void)E.error());
        }
        {
            // `void` specialization, non-allocator-aware and allocator-aware
            bsl::expected<void, int>       mV;
            const bsl::expected<void, int> V;
            bsl::expected<void, int>       mE(bsl::unexpect, 7);
            const bsl::expected<void, int> E(bsl::unexpect, 7);

            ASSERT_OPT_FAIL((void)mV.error());
            ASSERT_OPT_FAIL((void)V.error());
            ASSERT_OPT_PASS((void)mE.error());
            ASSERT_OPT_PASS((void)E.error());

            bsl::expected<void, bsl::string>       mAV;
            const bsl::expected<void, bsl::string> AV;
            bsl::expected<void, bsl::string>       mAE(bsl::unexpect, "e");
            const bsl::expected<void, bsl::string> AE(bsl::unexpect, "e");

            ASSERT_OPT_FAIL((void)mAV.error());
            ASSERT_OPT_FAIL((void)AV.error());
            ASSERT_OPT_PASS((void)mAE.error());
            ASSERT_OPT_PASS((void)AE.error());

            // `operator*` of the `void` specialization requires a value.
            ASSERT_OPT_PASS(*mV);
            ASSERT_OPT_PASS(*V);
            ASSERT_OPT_FAIL(*mE);
            ASSERT_OPT_FAIL(*E);
            ASSERT_OPT_PASS(*AV);
            ASSERT_OPT_FAIL(*AE);
        }

        if (verbose) printf("\t`operator*`/`operator->` on an error state\n");
        {
            bsl::expected<bsl::string, int>       mV(bsl::in_place, "v");
            const bsl::expected<bsl::string, int> V(bsl::in_place, "v");
            bsl::expected<bsl::string, int>       mE(bsl::unexpect, 7);
            const bsl::expected<bsl::string, int> E(bsl::unexpect, 7);

            ASSERT_OPT_PASS((void)*mV);
            ASSERT_OPT_PASS((void)*V);
            ASSERT_OPT_PASS((void)mV.operator->());
            ASSERT_OPT_PASS((void)V.operator->());

            ASSERT_OPT_FAIL((void)*mE);
            ASSERT_OPT_FAIL((void)*E);
            ASSERT_OPT_FAIL((void)mE.operator->());
            ASSERT_OPT_FAIL((void)E.operator->());
        }

        // Compile-time rejections.  Each of these must fail to compile:
        // define `U_COMPILE_FAIL` to its number to check by hand.
#if defined(U_COMPILE_FAIL)
#if 1 == U_COMPILE_FAIL
        bsl::expected<bsl::in_place_t, int> reservedInPlace;
#elif 2 == U_COMPILE_FAIL
        bsl::expected<bsl::unexpect_t, int> reservedUnexpect;
#elif 3 == U_COMPILE_FAIL
        bsl::expected<int, const int> constError;
#endif
#endif
      } break;
      case 18: {
        // --------------------------------------------------------------------
        // CONCERN: `noexcept` SPECIFICATIONS
        //
        // Concerns:
        // 1. The move constructor and move assignment are `noexcept` exactly
        //    when the standard says they are.
        // 2. The wide-contract observers `has_value` and `operator bool` are
        //    `noexcept`; the narrow-contract ones, including `operator*` of
        //    the `void` specialization, are deliberately not.  Default
        //    construction of the `void` specialization is `noexcept`.
        // 3. `emplace` is `noexcept` when the standard requires it, except
        //    when the value type is allocator-aware: then building the value
        //    with this object's allocator can throw where the plain
        //    constructor cannot.
        //
        // Plan:
        // 1. Apply the `noexcept` operator, and the `is_nothrow_*` traits, to
        //    each operation and compare with the standard.  (C-1..3)
        //
        // Testing:
        //   CONCERN: `noexcept` SPECIFICATIONS
        // --------------------------------------------------------------------

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT
        if (verbose) printf("\nCONCERN: `noexcept` SPECIFICATIONS"
                            "\n==================================\n");

        // C-1..3: `noexcept` specifications
        {
            if (verbose)
                printf("\tnoexcept specifications\n");

            // move constructor is noexcept
            {
                typedef bsl::expected<int, int> Exp;
                ASSERT(std::is_nothrow_move_constructible<Exp>::value);
            }

            // has_value() is noexcept
            {
                bsl::expected<int, int> e(42);
                ASSERT(noexcept(e.has_value()));
            }

            // operator bool is noexcept
            {
                bsl::expected<int, int> e(42);
                ASSERT(noexcept(static_cast<bool>(e)));
            }

            // `operator->`, `operator*`, and `error()` have narrow contracts
            // checked by `BSLS_ASSERT`, so they are deliberately *not*
            // `noexcept` -- see {Differences from (C++26) Standard} in the
            // header, and the negative tests in case 19.
            {
                bsl::expected<bsl::string, int> e(bsl::in_place,
                                                  "test");
                const bsl::expected<bsl::string, int> ce(
                                                     bsl::in_place,
                                                     "test");
                ASSERT(!noexcept(e.operator->()));
                ASSERT(!noexcept(ce.operator->()));
            }

            {
                bsl::expected<int, int> e(42);
                const bsl::expected<int, int> ce(42);
                ASSERT(!noexcept(*e));
                ASSERT(!noexcept(*ce));
            }

            {
                bsl::expected<int, int> e(bsl::unexpect, 1);
                const bsl::expected<int, int> ce(bsl::unexpect, 1);
                ASSERT(!noexcept(e.error()));
                ASSERT(!noexcept(ce.error()));
                ASSERT(!noexcept(MoveUtil::move(e).error()));
                ASSERT(!noexcept(MoveUtil::move(ce).error()));
            }
        }

        if (verbose) printf("\tconditional `noexcept` on move\n");
        {
            typedef bsl::expected<int, int>                     NoThrowBoth;
            typedef bsl::expected<ThrowingValue, int>           ThrowValue;
            typedef bsl::expected<int, ThrowingValue>           ThrowError;
            typedef bsl::expected<NothrowMovableValue, int>     NoThrowValue;

            ASSERT( bsl::is_nothrow_move_constructible<NoThrowBoth>::value);
            ASSERT(!bsl::is_nothrow_move_constructible<ThrowValue>::value);
            ASSERT(!bsl::is_nothrow_move_constructible<ThrowError>::value);
            ASSERT( bsl::is_nothrow_move_constructible<NoThrowValue>::value);

            ASSERT( std::is_nothrow_move_assignable<NoThrowBoth>::value);
            ASSERT(!std::is_nothrow_move_assignable<ThrowValue>::value);
            ASSERT(!std::is_nothrow_move_assignable<ThrowError>::value);

            ASSERT((bsl::is_nothrow_move_constructible<
                                               bsl::unexpected<int> >::value));
            ASSERT((!bsl::is_nothrow_move_constructible<
                                     bsl::unexpected<ThrowingValue> >::value));
            ASSERT((bsl::is_nothrow_move_constructible<
                               bsl::unexpected<NothrowMovableValue> >::value));

            // The `void` specialization is keyed on `E` alone.
            ASSERT((bsl::is_nothrow_move_constructible<
                                               bsl::expected<void,
                                                             int> >::value));
            ASSERT((!bsl::is_nothrow_move_constructible<
                                     bsl::expected<void,
                                                   ThrowingValue> >::value));
        }

        if (verbose) printf("\t`noexcept` on observers\n");
        {
            typedef bsl::expected<ThrowingValue, ThrowingValue> Obj;

            Obj        mX(bsl::in_place, 1);
            const Obj& X = mX;

            // Observers with no precondition are unconditionally `noexcept`.
            ASSERT(noexcept(X.has_value()));
            ASSERT(noexcept(static_cast<bool>(X)));

            // `operator*`, `operator->`, and `error()` have narrow contracts
            // checked by `BSLS_ASSERT`, so -- as documented in the
            // "Differences from the Standard" tables, and exactly as
            // `bsl::optional` does for its own `operator*` -- they are *not*
            // `noexcept`: a `noexcept` function cannot report a contract
            // violation through the throwing handler that `bsls_asserttest`
            // installs.  See test case 19.
            ASSERT(!noexcept(*mX));
            ASSERT(!noexcept(*X));
            ASSERT(!noexcept(*MoveUtil::move(mX)));
            ASSERT(!noexcept(mX.operator->()));
            ASSERT(!noexcept(X.operator->()));
            ASSERT(!noexcept(mX.error()));
            ASSERT(!noexcept(X.error()));
            ASSERT(!noexcept(MoveUtil::move(mX).error()));

            // `value()` is not `noexcept` either: it throws in the error
            // state.
            ASSERT(!noexcept(mX.value()));
            ASSERT(!noexcept(X.value()));

            // `unexpected::error()` has no precondition and stays `noexcept`.
            bsl::unexpected<int>        mU(1);
            const bsl::unexpected<int>& U = mU;
            ASSERT(noexcept(mU.error()));
            ASSERT(noexcept(U.error()));
        }

        if (verbose) printf("\t`emplace` is `noexcept`\n");
        {
            // C-3: `noexcept` exactly when the value type is not
            // allocator-aware, whichever the error type is.
            bsl::expected<int, int> mII(1);
            ASSERT(noexcept(mII.emplace(2)));

            bsl::expected<int, bsl::string> mIS(1);
            ASSERT(noexcept(mIS.emplace(2)));

            bsl::expected<bsl::string, int> mSI(bsl::unexpect, 1);
            ASSERT(!noexcept(mSI.emplace(bsl::string())));

            bsl::expected<bsl::string, bsl::string> mSS;
            ASSERT(!noexcept(mSS.emplace(bsl::string())));

            bsl::expected<void, int> mVI;
            ASSERT(noexcept(mVI.emplace()));

            bsl::expected<void, bsl::string> mV;
            ASSERT(noexcept(mV.emplace()));
        }

        if (verbose) printf("\t`void` specialization\n");
        {
            // As in the standard, default construction of the `void`
            // specialization is `noexcept`; its `operator*`, like the other
            // narrow-contract observers, is not.
            typedef bsl::expected<void, int>         ObjI;
            typedef bsl::expected<void, bsl::string> ObjS;

            ASSERT(noexcept(ObjI()));
            ASSERT(noexcept(ObjS()));
            ASSERT(std::is_nothrow_default_constructible<ObjI>::value);
            ASSERT(std::is_nothrow_default_constructible<ObjS>::value);

            const ObjI X;
            ASSERT(!noexcept(*X));
        }

        if (verbose)
            printf("\tallocator-extended move is not `noexcept`\n");
        {
            typedef bsl::expected<bsl::string, int> Obj;

            Obj  mX(bsl::in_place, "a string long enough to allocate");
            Obj *p = &mX;
            (void)p;

            ASSERT(!noexcept(Obj(bsl::allocator_arg,
                                 bsl::allocator<>(),
                                 MoveUtil::move(mX))));
            ASSERT(bsl::is_nothrow_move_constructible<Obj>::value);
        }
#else   // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT
        if (verbose) printf("\nCONCERN: `noexcept` SPECIFICATIONS"
                            "\n=================================="
                            "\nSKIPPED: no `noexcept` in this language mode"
                            "\n");
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT
      } break;
      case 17: {
        // --------------------------------------------------------------------
        // COMPONENT-PRIVATE TRAITS
        //
        // Concerns:
        // 1. `Expected_IsBslExpected` detects a specialization of
        //    `bsl::expected` and nothing else.
        // 2. `Unexpected_IsBslUnexpected`, which `bslstl_unexpected` provides
        //    and this component uses in its constraints, detects a
        //    specialization of `bsl::unexpected` and nothing else.
        //
        // Plan:
        // 1. Instantiate each trait with matching and non-matching types and
        //    verify `value`.  (C-1..2)
        //
        // Testing:
        //   COMPONENT-PRIVATE TRAITS
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOMPONENT-PRIVATE TRAITS"
                            "\n========================\n");

        if (verbose) printf("\t`Expected_IsBslUnexpected`\n");
        {
            ASSERT(!(bsl::Unexpected_IsBslUnexpected<int>::value));
            ASSERT(!(bsl::Unexpected_IsBslUnexpected<bsl::string>::value));
            ASSERT(!(bsl::Unexpected_IsBslUnexpected<
                                        bsl::expected<int, int> >::value));

            ASSERT((bsl::Unexpected_IsBslUnexpected<
                                          bsl::unexpected<int> >::value));
            ASSERT((bsl::Unexpected_IsBslUnexpected<
                                  bsl::unexpected<bsl::string> >::value));

            ASSERT(!bsl::Unexpected_IsBslUnexpected<int>::value);
            ASSERT((bsl::Unexpected_IsBslUnexpected<
                                               bsl::unexpected<int> >::value));
        }

        if (verbose) printf("\t`Expected_IsBslExpected`\n");
        {
            ASSERT(!(bsl::Expected_IsBslExpected<int>::value));
            ASSERT(!(bsl::Expected_IsBslExpected<bsl::string>::value));
            ASSERT(!(bsl::Expected_IsBslExpected<
                                        bsl::unexpected<int> >::value));

            ASSERT((bsl::Expected_IsBslExpected<
                                        bsl::expected<int, int> >::value));
            ASSERT((bsl::Expected_IsBslExpected<
                       bsl::expected<bsl::string, bsl::string> >::value));
            ASSERT((bsl::Expected_IsBslExpected<
                                       bsl::expected<void, int> >::value));

            ASSERT(!bsl::Expected_IsBslExpected<int>::value);
            ASSERT((bsl::Expected_IsBslExpected<
                                              bsl::expected<int,
                                                            int> >::value));
            ASSERT((bsl::Expected_IsBslExpected<
                                             bsl::expected<void,
                                                           int> >::value));
        }
      } break;
      case 16: {
        // --------------------------------------------------------------------
        // EXCEPTION SAFETY AND STATE PRESERVATION
        //
        // Concerns:
        // 1. An assignment that changes the engaged alternative and throws
        //    leaves the object in its prior state.
        // 2. `bsl::expected` never enters a `valueless_by_exception`-like
        //    state -- `std::expected` has no such state, and the constraints
        //    promise a guarantee the body must deliver.
        // 3. A constructor that throws leaks nothing.
        //
        // Plan:
        // 1. Drive each cross-state assignment with a value type whose
        //    construction throws on demand, and verify afterwards that
        //    `has_value` and the contained alternative are unchanged.
        //    (C-1..2)
        // 2. Verify with the test allocators that a throwing construction
        //    leaves no outstanding blocks.  (C-3)
        // 3. Repeat plan 1 for allocator-aware alternatives, failing the
        //    target's allocations one at a time: each cross-state assignment
        //    from an object or argument with a different allocator, and a
        //    `swap` of a value with an error.  An allocator-extended
        //    construction can throw where the plain one cannot: the move of
        //    a `bsl::string` copies when the allocators differ.  Do the same
        //    for `emplace` with an allocator-aware value type.  (C-1..2)
        // 4. Assign a value over an error where only the value type's move is
        //    known not to throw, the error type's restore is armed to throw,
        //    and building the value throws.  Verify the error is intact.
        //    Below C++11 this checks that the value is built first, rather
        //    than the error stashed.  (C-1..3)
        //
        // Testing:
        //   EXCEPTION SAFETY AND STATE PRESERVATION
        // --------------------------------------------------------------------
#ifdef BDE_BUILD_TARGET_EXC

        if (verbose) printf("\nEXCEPTION SAFETY AND STATE PRESERVATION"
                            "\n=======================================\n");

        if (verbose)
            printf("\tvalue -> error, error type not nothrow-movable\n");
        {
            // `T` is nothrow-move-constructible and `E` is not, so the
            // implementation must stash the value and put it back.
            typedef bsl::expected<int, ThrowingValue> Obj;

            const int k_INITIAL_LIVE = ThrowingValue::numLive();
            {
                Obj mX(42);

                const bsl::unexpected<ThrowingValue> u(ThrowingValue(7));

                ThrowingValue::throwAfter(0);  // next copy throws

                bool caught = false;
                BSLS_TRY {
                    mX = u;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 7 == ex.d_value);
                }
                ThrowingValue::neverThrow();

                ASSERT(caught);
                ASSERT(mX.has_value());                 // C-1: state intact
                ASSERTV(*mX, 42 == *mX);                // C-1: value intact
            }
            ASSERTV(ThrowingValue::numLive(),
                    k_INITIAL_LIVE == ThrowingValue::numLive());  // C-3
        }

        if (verbose)
            printf("\tvalue -> error, error type nothrow-movable\n");
        {
            // `E` is nothrow-move-constructible, so the implementation must
            // build the new error first and only then commit.
            typedef bsl::expected<ThrowingValue, NothrowMovableValue> Obj;

            const int k_LIVE_T = ThrowingValue::numLive();
            const int k_LIVE_E = NothrowMovableValue::numLive();
            {
                Obj mX(bsl::in_place, 42);

                const bsl::unexpected<NothrowMovableValue> u(
                                                   NothrowMovableValue(7));

                NothrowMovableValue::throwAfter(0);  // next copy throws

                bool caught = false;
                BSLS_TRY {
                    mX = u;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 7 == ex.d_value);
                }
                NothrowMovableValue::neverThrow();

                ASSERT(caught);
                ASSERT(mX.has_value());
                ASSERTV(mX->value(), 42 == mX->value());
            }
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE_T == ThrowingValue::numLive());
            ASSERTV(NothrowMovableValue::numLive(),
                    k_LIVE_E == NothrowMovableValue::numLive());
        }

        if (verbose) printf("\terror -> value via `operator=(U&&)`\n");
        {
            typedef bsl::expected<NothrowMovableValue, int> Obj;

            const int k_LIVE = NothrowMovableValue::numLive();
            {
                Obj mX(bsl::unexpect, 99);

                const NothrowMovableValue newValue(5);

                NothrowMovableValue::throwAfter(0);  // next copy throws

                bool caught = false;
                BSLS_TRY {
                    mX = newValue;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 5 == ex.d_value);
                }
                NothrowMovableValue::neverThrow();

                ASSERT(caught);
                ASSERT(!mX.has_value());                // state intact
                ASSERTV(mX.error(), 99 == mX.error());  // error intact
            }
            ASSERTV(NothrowMovableValue::numLive(),
                    k_LIVE == NothrowMovableValue::numLive());
        }

        if (verbose) printf("\terror -> value via copy assignment\n");
        {
            typedef bsl::expected<NothrowMovableValue, int> Obj;

            const int k_LIVE = NothrowMovableValue::numLive();
            {
                Obj       mX(bsl::unexpect, 99);
                const Obj Y(bsl::in_place, 5);

                NothrowMovableValue::throwAfter(0);

                bool caught = false;
                BSLS_TRY {
                    mX = Y;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException&) {
                    caught = true;
                }
                NothrowMovableValue::neverThrow();

                ASSERT(caught);
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 99 == mX.error());
            }
            ASSERTV(NothrowMovableValue::numLive(),
                    k_LIVE == NothrowMovableValue::numLive());
        }

        if (verbose) printf("\tvalue -> error, `void` specialization\n");
        {
            // For `expected<void, E>` the standard requires only that the
            // value state be preserved if constructing the error throws.
            typedef bsl::expected<void, NothrowMovableValue> Obj;

            const int k_LIVE = NothrowMovableValue::numLive();
            {
                Obj mX;
                ASSERT(mX.has_value());

                const bsl::unexpected<NothrowMovableValue> u(
                                                   NothrowMovableValue(7));

                NothrowMovableValue::throwAfter(0);

                bool caught = false;
                BSLS_TRY {
                    mX = u;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException&) {
                    caught = true;
                }
                NothrowMovableValue::neverThrow();

                ASSERT(caught);
                ASSERT(mX.has_value());
            }
            ASSERTV(NothrowMovableValue::numLive(),
                    k_LIVE == NothrowMovableValue::numLive());
        }

        if (verbose) printf("\tno leaks when a constructor throws\n");
        {
            typedef bsl::expected<ThrowingValue, int> Obj;

            const int k_LIVE = ThrowingValue::numLive();

            ThrowingValue::throwAfter(0);
            bool caught = false;
            BSLS_TRY {
                const ThrowingValue v(1);
                Obj                 mX(v);
                ASSERTV("exception not thrown", false);
            }
            BSLS_CATCH(const TestException&) {
                caught = true;
            }
            ThrowingValue::neverThrow();

            ASSERT(caught);
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE == ThrowingValue::numLive());
        }

        if (verbose)
            printf("\terror -> value, value type not nothrow-movable\n");
        {
            // Neither nothrow-constructible from a `ThrowingValue` nor
            // nothrow-movable, so the implementation must stash the error
            // and restore it if constructing the value throws.
            typedef bsl::expected<ThrowingValue, int> Obj;

            const int k_LIVE = ThrowingValue::numLive();
            {
                Obj mX(bsl::unexpect, 99);
                mX = ThrowingValue(5);
                ASSERT(mX.has_value());
                ASSERTV(mX->value(), 5 == mX->value());
            }
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE == ThrowingValue::numLive());

            {
                Obj mX(bsl::unexpect, 99);

                ThrowingValue::throwAfter(0);  // next move throws

                bool caught = false;
                BSLS_TRY {
                    mX = ThrowingValue(7);
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 7 == ex.d_value);
                }
                ThrowingValue::neverThrow();

                ASSERT(caught);
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 99 == mX.error());
            }
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE == ThrowingValue::numLive());
        }

        if (verbose) printf("\tallocator-aware, unequal allocators\n");

        testAssignmentUnderAllocationFailure<int>();
        testAssignmentUnderAllocationFailure<bsl::string>();

        if (verbose) printf("\tallocator-aware `emplace`\n");

        testEmplaceUnderAllocationFailure<int>();
        testEmplaceUnderAllocationFailure<bsl::string>();

        if (verbose) printf("\t`emplace` when neither move is safe\n");
        {
#if defined(BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE) &&                       \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY)
            // `EmplaceValue` satisfies `emplace`'s constraint, but building
            // it with an allocator, and moving it, can throw.  With an error
            // whose move can also throw, neither a commit nor a rollback is
            // safe, so `emplace` is not offered.
            ASSERT(!(HasEmplace<bsl::expected<EmplaceValue, ThrowingValue>,
                                int>::value));
            ASSERT( (HasEmplace<bsl::expected<EmplaceValue, int>,
                                int>::value));
            ASSERT( (HasEmplace<bsl::expected<int, ThrowingValue>,
                                int>::value));
#endif

            // With an error whose move cannot throw, a failure that persists
            // through the rollback still leaves the error in place.
            bslma::TestAllocator ta("emplace");

            bsl::expected<EmplaceValue, int> mX(bsl::allocator_arg,
                                                &ta,
                                                bsl::unexpect,
                                                7);

            EmplaceValue::s_throw = true;
            bool caught = false;
            BSLS_TRY {
                mX.emplace(3);
            }
            BSLS_CATCH(const EmplaceFailure&) {
                caught = true;
            }
            EmplaceValue::s_throw = false;

            ASSERT(caught);
            ASSERT(!isValueless(mX));
            ASSERT(!mX.has_value() && 7 == mX.error());
        }

        if (verbose)
            printf("\tallocator-aware swap of a value and an error\n");
        {
            // `bsltf::AllocTestType` has no move constructor, so each move
            // of the value is a copy that allocates.  The error, an `int`,
            // has a non-throwing move, so [expected.object.swap] requires
            // both states and the error to survive if the swap throws.  The
            // copy throws before it touches its source, so both operands are
            // unchanged.
            typedef bsl::expected<bsltf::AllocTestType, int> Obj;

            for (int dir = 0; dir < 2; ++dir) {
                for (int limit = 0; limit < 16; ++limit) {
                    bslma::TestAllocator ta("swap", veryVeryVeryVerbose);

                    Obj mX(bsl::allocator_arg, &ta, bsl::unexpect, 1);
                    Obj mY(bsl::allocator_arg, &ta, bsl::in_place, 2);

                    ta.setAllocationLimit(limit);
                    bool done = false;
                    BSLS_TRY {
                        if (dir) {
                            mY.swap(mX);
                        }
                        else {
                            mX.swap(mY);
                        }
                        done = true;
                    }
                    BSLS_CATCH(const bslma::TestAllocatorException&) {
                    }
                    ta.setAllocationLimit(-1);

                    ASSERTV(dir, limit, !isValueless(mX));
                    ASSERTV(dir, limit, !isValueless(mY));
                    if (isValueless(mX) || isValueless(mY)) {
                        break;
                    }
                    if (done) {
                        ASSERTV(dir, limit, mX.has_value());
                        ASSERTV(dir, limit, 2 == mX->data());
                        ASSERTV(dir, limit, !mY.has_value());
                        ASSERTV(dir, limit, 1 == mY.error());
                        break;
                    }
                    ASSERTV(dir, limit, !mX.has_value());      // C-1
                    ASSERTV(dir, limit, 1 == mX.error());
                    ASSERTV(dir, limit, mY.has_value());
                    ASSERTV(dir, limit, 2 == mY->data());
                }
            }
        }

        if (verbose)
            printf("\terror -> value, only the value nothrow-movable\n");
        {
            // Only `T`'s move is known not to throw, in every language mode.
            // The implementation must build the value first: stashing the
            // error would rely on `E`'s move, which can throw, so a failed
            // build could fail to put the error back.  Arm `E` to survive one
            // copy or move and throw on the next, so a stash succeeds and a
            // restore throws.
            typedef bsl::expected<NothrowMovableValue, ThrowingValue> Obj;

            const int k_LIVE_T = NothrowMovableValue::numLive();
            const int k_LIVE_E = ThrowingValue::numLive();
            {
                Obj mX(bsl::unexpect, 7);

                const NothrowMovableValue v(42);

                NothrowMovableValue::throwAfter(0);  // next copy throws
                ThrowingValue::throwAfter(1);        // second op throws

                bool caught = false;
                BSLS_TRY {
                    mX = v;
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 42 == ex.d_value);
                }
                NothrowMovableValue::neverThrow();
                ThrowingValue::neverThrow();

                ASSERT(caught);
                ASSERT(!isValueless(mX));               // C-2
                if (!isValueless(mX)) {
                    ASSERT(!mX.has_value());            // C-1: state intact
                    ASSERTV(mX.error().value(),
                            7 == mX.error().value());   // C-1: error intact
                }
            }
            ASSERTV(NothrowMovableValue::numLive(),
                    k_LIVE_T == NothrowMovableValue::numLive());  // C-3
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE_E == ThrowingValue::numLive());        // C-3
        }
#else   // BDE_BUILD_TARGET_EXC
        if (verbose) printf("\nEXCEPTION SAFETY AND STATE PRESERVATION"
                            "\nSKIPPED: exceptions are disabled\n");
#endif  // BDE_BUILD_TARGET_EXC
      } break;
      case 15: {
        // --------------------------------------------------------------------
        // `value()` THROWS `bad_expected_access`
        //
        // Concerns:
        // 1. `value()` on an `expected` that holds an error throws a
        //    `bsl::bad_expected_access<t_ERROR_TYPE>` carrying that error.
        // 2. The thrown exception can be caught by reference to the `void`
        //    specialization or to `std::exception`.
        // 3. The rvalue-qualified overloads move the error into the exception
        //    rather than copying it.
        // 4. An error type whose namespace declares its own `as_const` does
        //    not make `value()` ambiguous.
        //
        // Plan:
        // 1. Call each `value()` overload on an error-state object and verify
        //    the exception's `error()` and `what()`.  (C-1..2)
        // 2. Call `value()` on an rvalue holding a move-tracking error type
        //    and verify that the error was moved.  (C-3)
        // 3. Call `value()` on `const` and non-`const` lvalues of each
        //    storage layer with `AdlAsConst::Error`.  (C-4)
        //
        // Testing:
        //   `value()` throws `bad_expected_access<E>`
        // --------------------------------------------------------------------
#ifdef BDE_BUILD_TARGET_EXC

        if (verbose) printf("\n`value()` THROWS `bad_expected_access`"
                            "\n======================================\n");


        if (verbose)
            printf("\nBAD_EXPECTED_ACCESS TEST\n"
                     "========================\n");

        // C-4: an error type whose namespace has its own `as_const`.
        {
            typedef AdlAsConst::Error              Error;
            typedef bsl::bad_expected_access<Error> Exception;

            bsl::expected<int, Error>          mX(bsl::unexpect, 1);
            bsl::expected<bsl::string, Error>  mY(bsl::unexpect, 2);
            bsl::expected<void, Error>         mZ(bsl::unexpect, 3);
            const bsl::expected<int, Error>&         X = mX;
            const bsl::expected<bsl::string, Error>& Y = mY;
            const bsl::expected<void, Error>&        Z = mZ;

            int caught = 0;
            BSLS_TRY { (void)mX.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            BSLS_TRY { (void)X.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            BSLS_TRY { (void)mY.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            BSLS_TRY { (void)Y.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            BSLS_TRY { mZ.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            BSLS_TRY { Z.value(); }
            BSLS_CATCH(const Exception& e) { caught += e.error().d_value; }
            ASSERTV(caught, 1 + 1 + 2 + 2 + 3 + 3 == caught);
        }

        // Simple error value
        bsl::expected<int, bsl::string> e1(bsl::unexpect,
                                           bsl::string("simple error"));

        ASSERT(!e1.has_value());
        BSLS_TRY {
            (void)e1.value();
            ASSERTV("Expected exception not thrown", false);
        }
        BSLS_CATCH(const bsl::bad_expected_access<bsl::string>& ex) {
            ASSERT(ex.error() == "simple error");
            ASSERT(ex.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());

            bsl::bad_expected_access<bsl::string> ey = ex;
            ASSERT(ey.error() == "simple error");
            ASSERT(ey.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());

            bsl::bad_expected_access<bsl::string> emv = ex;
            bsl::bad_expected_access<bsl::string> ez(MoveUtil::move(emv));
            ASSERT(ez.error() == "simple error");
            ASSERT(ez.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());
        }

        // Distinct error value to ensure we don't get a stale error
        bsl::expected<int, bsl::string> e2(bsl::unexpect,
                                           bsl::string("another error"));

        ASSERT(!e2.has_value());
        BSLS_TRY {
            (void)e2.value();
            ASSERTV("Expected exception not thrown", false);
        }
        BSLS_CATCH(const bsl::bad_expected_access<bsl::string>& ex) {
            ASSERT(ex.error() == "another error");
            // Sanity check: the allocator-aware error type used the global
            // allocator, not the default one.
            ASSERT(ex.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());

            bsl::bad_expected_access<bsl::string> ey = ex;
            ASSERT(ey.error() == "another error");
            ASSERT(ey.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());

            bsl::bad_expected_access<bsl::string> emv = ex;
            bsl::bad_expected_access<bsl::string> ez(MoveUtil::move(emv));
            ASSERT(ez.error() == "another error");
            ASSERT(ez.error().get_allocator().mechanism() ==
                   bslma::Default::globalAllocator());
        }

        // Non-allocator aware error type
        bsl::expected<int, int> e3(bsl::unexpect, 42);
        ASSERT(!e3.has_value());
        BSLS_TRY {
            (void)e3.value();
            ASSERTV("Expected exception not thrown", false);
        }
        BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
            ASSERT(ex.error() == 42);
            bsl::bad_expected_access<int> ey = ex;
        }

        // C-2: catch by reference to `bad_expected_access<void>`.
        {
            bsl::expected<int, int> e(bsl::unexpect, 7);
            bool                    caught = false;
            BSLS_TRY {
                (void)e.value();
                ASSERTV("Expected exception not thrown", false);
            }
            BSLS_CATCH(const bsl::bad_expected_access<void>& ex) {
                caught = true;
                ASSERT(0 == strcmp("Bad expected access", ex.what()));
            }
            ASSERT(caught);
        }

        // C-2: catch by reference to `std::exception`.
        {
            bsl::expected<int, int> e(bsl::unexpect, 7);
            bool                    caught = false;
            BSLS_TRY {
                (void)e.value();
                ASSERTV("Expected exception not thrown", false);
            }
            BSLS_CATCH(const std::exception&) {
                caught = true;
            }
            ASSERT(caught);
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        // C-3: the rvalue-qualified overload moves the error into the
        // exception rather than copying it.
        {
            typedef bsl::expected<int, LifecycleTracker> Obj;

            LifecycleTracker::resetCounters();
            {
                Obj e(bsl::unexpect, LifecycleTracker(9));
                LifecycleTracker::resetCounters();
                BSLS_TRY {
                    (void)MoveUtil::move(e).value();
                    ASSERTV("Expected exception not thrown", false);
                }
                BSLS_CATCH(
                        const bsl::bad_expected_access<LifecycleTracker>& ex) {
                    ASSERTV(ex.error().getValue(),
                            9 == ex.error().getValue());
                }
            }
            ASSERTV(LifecycleTracker::numMoveConstructions(),
                    0 < LifecycleTracker::numMoveConstructions());
            ASSERTV(LifecycleTracker::numCopyConstructions(),
                    0 == LifecycleTracker::numCopyConstructions());
        }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#else   // BDE_BUILD_TARGET_EXC
        if (verbose) printf("\n`value()` THROWS `bad_expected_access`"
                            "\nSKIPPED: exceptions are disabled\n");
#endif  // BDE_BUILD_TARGET_EXC
      } break;
      case 14: {
        // --------------------------------------------------------------------
        // ALLOCATOR PROPAGATION AND TRAITS
        //
        // Concerns:
        // 1. `bsl::expected<T, E>` is allocator-aware if and only if `T` or
        //    `E` is, and declares the matching traits and `allocator_type`.
        // 2. Every constructor has an allocator-extended counterpart that uses
        //    the supplied allocator for whichever alternative it constructs.
        // 3. The copy constructor uses the currently installed default
        //    allocator; the move constructor propagates the source's.
        // 4. Assignment never changes an object's allocator.
        // 5. No allocator-extended operation reaches for the default
        //    allocator.
        // 6. `get_allocator` reports the allocator in use.
        //
        // Plan:
        // 1. Check the traits for allocator-aware and non-allocator-aware
        //    instantiations.  (C-1)
        // 2. Exercise each allocator-extended constructor with a test
        //    allocator and verify propagation through `get_allocator` and
        //    through the contained object's own accessor.  (C-2..3, C-6)
        // 3. Assign between objects with different allocators and verify
        //    neither changed.  (C-4)
        // 4. Wrap the allocator-extended operations in a
        //    `bslma::TestAllocatorMonitor` on the default allocator.  (C-5)
        //
        // Testing:
        //   expected(allocator_arg_t, allocator_type, const expected&);
        //   expected(allocator_arg_t, allocator_type, expected&&);
        //   expected(allocator_arg_t, alloc, const expected<U, G>&);
        //   expected(allocator_arg_t, alloc, expected<U, G>&&);
        //   template <class U> expected(allocator_arg_t, allocator_type, U&&);
        //   template <class G> expected(allocator_arg_t, alloc, const unexp&);
        //   template <class G> expected(allocator_arg_t, alloc, unexpected&&);
        //   expected(allocator_arg_t, alloc, in_place_t, A&&...);
        //   expected(allocator_arg_t, alloc, unexpect_t, A&&...);
        //   allocator_type get_allocator() const;
        // --------------------------------------------------------------------

        if (verbose) printf("\nALLOCATOR PROPAGATION AND TRAITS"
                            "\n================================\n");

        // C-2..3, C-6: allocator-extended constructors
        {
            if (verbose)
                printf("\tAllocator-extended constructors\n");

            bslma::TestAllocator ta("test", veryVeryVeryVerbose);

            // Default construction with allocator
            {
                bsl::expected<bsl::string, bsl::string> e(
                                                        bsl::allocator_arg,
                                                        &ta);
                ASSERT(e.has_value());
                ASSERT(*e == "");
                ASSERTV((void *)e->get_allocator().mechanism(),
                        &ta == e->get_allocator().mechanism());
            }

            // Value construction with allocator
            {
                bsl::expected<bsl::string, bsl::string> e(
                                                      bsl::allocator_arg,
                                                      &ta,
                                                      "hello");
                ASSERT(e.has_value());
                ASSERTV(e->c_str(), "hello" == *e);
                ASSERTV((void *)e->get_allocator().mechanism(),
                        &ta == e->get_allocator().mechanism());
            }

            // Unexpected construction with allocator
            {
                bsl::unexpected<bsl::string> ue(bsl::in_place, "oops");
                bsl::expected<bsl::string, bsl::string> e(
                                                        bsl::allocator_arg,
                                                        &ta,
                                                        ue);
                ASSERT(!e.has_value());
                ASSERTV(e.error().c_str(), "oops" == e.error());
                ASSERTV(
                     (void *)e.error().get_allocator().mechanism(),
                     &ta == e.error().get_allocator().mechanism());
            }

            // In-place value with allocator
            {
                bsl::expected<bsl::string, bsl::string> e(
                                                      bsl::allocator_arg,
                                                      &ta,
                                                      bsl::in_place,
                                                      5,
                                                      'a');
                ASSERT(e.has_value());
                ASSERTV(e->c_str(), "aaaaa" == *e);
                ASSERTV((void *)e->get_allocator().mechanism(),
                        &ta == e->get_allocator().mechanism());
            }

            // In-place error with allocator
            {
                bsl::expected<bsl::string, bsl::string> e(
                                                       bsl::allocator_arg,
                                                       &ta,
                                                       bsl::unexpect,
                                                       3,
                                                       'z');
                ASSERT(!e.has_value());
                ASSERTV(e.error().c_str(), "zzz" == e.error());
                ASSERTV(
                     (void *)e.error().get_allocator().mechanism(),
                     &ta == e.error().get_allocator().mechanism());
            }

            // Copy construction with allocator
            {
                bsl::expected<bsl::string, bsl::string> e1(
                                                       bsl::allocator_arg,
                                                       &ta,
                                                       bsl::in_place,
                                                       "copy me");
                bslma::TestAllocator ta2("test2", veryVeryVeryVerbose);
                bsl::expected<bsl::string, bsl::string> e2(
                                                        bsl::allocator_arg,
                                                        &ta2,
                                                        e1);
                ASSERT(e2.has_value());
                ASSERTV(e2->c_str(), "copy me" == *e2);
                ASSERTV((void *)e2->get_allocator().mechanism(),
                        &ta2 == e2->get_allocator().mechanism());
            }

            // Move construction with allocator
            {
                bsl::expected<bsl::string, bsl::string> e1(
                                                       bsl::allocator_arg,
                                                       &ta,
                                                       bsl::in_place,
                                                       "move me");
                bslma::TestAllocator ta2("test2", veryVeryVeryVerbose);
                bsl::expected<bsl::string, bsl::string> e2(
                                                     bsl::allocator_arg,
                                                     &ta2,
                                                     MoveUtil::move(e1));
                ASSERT(e2.has_value());
                ASSERTV(e2->c_str(), "move me" == *e2);
                ASSERTV((void *)e2->get_allocator().mechanism(),
                        &ta2 == e2->get_allocator().mechanism());
            }
        }

        // C-1: `bsl::uses_allocator` and `bslma::UsesBslmaAllocator` traits
        {
            if (verbose)
                printf("\tuses_allocator and UsesBslmaAllocator traits\n");

            // `bsl::expected` with non-allocator-aware value and error types
            {
                typedef bsl::expected<int, int> Exp;
                ASSERTV(HasAllocatorType<Exp>::value,
                        false == HasAllocatorType<Exp>::value);
                ASSERT(!(bsl::uses_allocator<Exp, bsl::allocator<> >::value));
                ASSERT(!(bslma::UsesBslmaAllocator<Exp>::value));
            }

            // `bsl::expected` with allocator-aware value type and
            // non-allocator-aware error type
            {
                typedef bsl::expected<bsl::string, int> Exp;
                ASSERT(HasAllocatorType<Exp>::value);
                ASSERT((bsl::is_same<Exp::allocator_type,
                                     bsl::allocator<> >::value));
                ASSERT((bsl::uses_allocator<Exp, bsl::allocator<> >::value));
                ASSERT((bslma::UsesBslmaAllocator<Exp>::value));
            }

            // `bsl::expected` with non-allocator-aware value type and
            // allocator-aware error type
            {
                typedef bsl::expected<int, bsl::string> Exp;
                ASSERT(HasAllocatorType<Exp>::value);
                ASSERT((bsl::is_same<Exp::allocator_type,
                                     bsl::allocator<> >::value));
                ASSERT((bsl::uses_allocator<Exp, bsl::allocator<> >::value));
                ASSERT((bslma::UsesBslmaAllocator<Exp>::value));
            }

            // `bsl::expected` with allocator-aware value and error types
            {
                typedef bsl::expected<bsl::string, bsl::string> Exp;
                ASSERT(HasAllocatorType<Exp>::value);
                ASSERT((bsl::is_same<Exp::allocator_type,
                                     bsl::allocator<> >::value));
                ASSERT((bsl::uses_allocator<Exp, bsl::allocator<> >::value));
                ASSERT((bslma::UsesBslmaAllocator<Exp>::value));
            }
        }


        if (verbose)
            printf("\nALLOCATOR PROPAGATION AND DEFAULT-ALLOCATOR DISCIPLINE"
                   "\n======================================================"
                   "\n");

        // A string long enough that `bsl::string` must allocate.
        const char *const k_LONG  = "a string long enough to always allocate";
        const char *const k_LONG2 = "another string that also always allocs";

        bslma::TestAllocator da("default", veryVeryVeryVerbose);
        bslma::TestAllocator ta("supplied", veryVeryVeryVerbose);
        bslma::TestAllocator tb("other", veryVeryVeryVerbose);

        bslma::DefaultAllocatorGuard dag(&da);

        if (verbose) printf("\tAA `expected` is copy constructible\n");
        {
            // C-1: this is the basic value-semantic requirement that the
            // allocator-aware layout must satisfy just as the
            // non-allocator-aware one does.
            typedef bsl::expected<bsl::string, int>         ValueAA;
            typedef bsl::expected<int, bsl::string>         ErrorAA;
            typedef bsl::expected<bsl::string, bsl::string> BothAA;

            const ValueAA v1(bsl::in_place, k_LONG);
            const ValueAA v2(v1);
            ASSERT(v2.has_value());
            ASSERT(k_LONG == *v2);

            const ValueAA v3(bsl::unexpect, 7);
            const ValueAA v4(v3);
            ASSERT(!v4.has_value());
            ASSERTV(v4.error(), 7 == v4.error());

            const ErrorAA e1(bsl::unexpect, k_LONG);
            const ErrorAA e2(e1);
            ASSERT(!e2.has_value());
            ASSERT(k_LONG == e2.error());

            const BothAA b1(bsl::in_place, k_LONG);
            const BothAA b2(b1);
            ASSERT(b2.has_value());
            ASSERT(k_LONG == *b2);

            // ... and copy assignable
            ValueAA mX(bsl::in_place, "short");
            mX = v1;
            ASSERT(mX.has_value());
            ASSERT(k_LONG == *mX);
        }

        if (verbose)
            printf("\tunextended copy uses the default allocator\n");
        {
            // C-2
            typedef bsl::expected<bsl::string, int> Obj;

            const Obj original(bsl::allocator_arg, &ta, bsl::in_place, k_LONG);
            ASSERT(&ta == original.get_allocator().mechanism());

            const Obj copy(original);
            ASSERTV(&da == copy.get_allocator().mechanism());
            ASSERT(k_LONG == *copy);
        }

        if (verbose)
            printf("\tunextended move takes the source's allocator\n");
        {
            // C-2
            typedef bsl::expected<bsl::string, int> Obj;

            Obj original(bsl::allocator_arg, &ta, bsl::in_place, k_LONG);

            bslma::TestAllocatorMonitor dam(&da);

            const Obj moved(MoveUtil::move(original));

            ASSERTV(&ta == moved.get_allocator().mechanism());
            ASSERT(k_LONG == *moved);
            ASSERT(dam.isTotalSame());  // a true move: no new allocation
        }

        if (verbose)
            printf("\tallocator-extended constructors\n");
        {
            // C-3, C-4
            typedef bsl::expected<bsl::string, bsl::string> Obj;

            {   // in_place
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, bsl::in_place, k_LONG);
                ASSERT(X.has_value());
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // unexpect
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, bsl::unexpect, k_LONG);
                ASSERT(!X.has_value());
                ASSERT(k_LONG == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // from a value
                const bsl::string s(k_LONG, &tb);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, s);
                ASSERT(X.has_value());
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // from an `unexpected`
                const bsl::unexpected<bsl::string> u(bsl::allocator_arg,
                                                     &tb,
                                                     k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, u);
                ASSERT(!X.has_value());
                ASSERT(k_LONG == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // extended copy
                const Obj original(bsl::allocator_arg,
                                   &tb,
                                   bsl::in_place,
                                   k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, original);
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // extended move
                Obj original(bsl::allocator_arg, &tb, bsl::in_place, k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, MoveUtil::move(original));
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // extended move from an rvalue `unexpected`
                bsl::unexpected<bsl::string> u(bsl::allocator_arg,
                                               &tb,
                                               k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, MoveUtil::move(u));
                ASSERT(!X.has_value());
                ASSERT(k_LONG == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        if (verbose)
            printf("\tallocator-extended constructors with an initializer "
                   "list\n");
        {
            // C-3, C-4
            typedef bsl::expected<bsl::vector<int>, bsl::vector<int> > ObjIL;

            {   // in_place
                bslma::TestAllocatorMonitor dam(&da);
                const ObjIL X(bsl::allocator_arg,
                              &ta,
                              bsl::in_place,
                              {1, 2, 3});
                ASSERT(X.has_value());
                ASSERTV(X->size(), 3u == X->size());
                ASSERT(1 == (*X)[0]);
                ASSERT(2 == (*X)[1]);
                ASSERT(3 == (*X)[2]);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {   // unexpect
                bslma::TestAllocatorMonitor dam(&da);
                const ObjIL X(bsl::allocator_arg,
                              &ta,
                              bsl::unexpect,
                              {4, 5, 6});
                ASSERT(!X.has_value());
                ASSERTV(X.error().size(), 3u == X.error().size());
                ASSERT(4 == X.error()[0]);
                ASSERT(5 == X.error()[1]);
                ASSERT(6 == X.error()[2]);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
        }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS

        if (verbose)
            printf("\tallocator-extended converting constructors\n");
        {
            // C-3: the converting constructors must direct-initialize the
            // target alternative with the supplied allocator rather than
            // building a temporary (which would use the default allocator).
            typedef bsl::expected<bsl::string, bsl::string> Source;
            typedef bsl::expected<bsl::string, bsl::string> Target;

            {   // value state, lvalue source
                const Source src(bsl::allocator_arg,
                                 &tb,
                                 bsl::in_place,
                                 k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Target X(bsl::allocator_arg, &ta, src);
                ASSERT(X.has_value());
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERTV(dam.isTotalSame());
            }
            {   // error state, lvalue source
                const Source src(bsl::allocator_arg,
                                 &tb,
                                 bsl::unexpect,
                                 k_LONG2);
                bslma::TestAllocatorMonitor dam(&da);
                const Target X(bsl::allocator_arg, &ta, src);
                ASSERT(!X.has_value());
                ASSERT(k_LONG2 == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERTV(dam.isTotalSame());
            }
            {   // value state, rvalue source
                Source src(bsl::allocator_arg, &tb, bsl::in_place, k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Target X(bsl::allocator_arg, &ta, MoveUtil::move(src));
                ASSERT(X.has_value());
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERTV(dam.isTotalSame());
            }
        }

        if (verbose)
            printf("\tconverting construction between distinct types\n");
        {
            // C-3, with a genuine type change on both sides.
            typedef bsl::expected<const char *, const char *> Source;
            typedef bsl::expected<bsl::string, bsl::string>   Target;

            {
                const Source src(k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Target X(bsl::allocator_arg, &ta, src);
                ASSERT(X.has_value());
                ASSERT(k_LONG == *X);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERTV(dam.isTotalSame());
            }
            {
                const Source src(bsl::unexpect, k_LONG2);
                bslma::TestAllocatorMonitor dam(&da);
                const Target X(bsl::allocator_arg, &ta, src);
                ASSERT(!X.has_value());
                ASSERT(k_LONG2 == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERTV(dam.isTotalSame());
            }
        }

        if (verbose) printf("\tassignment does not change the allocator\n");
        {
            // C-6
            typedef bsl::expected<bsl::string, bsl::string> Obj;

            Obj       mX(bsl::allocator_arg, &ta, bsl::in_place, "x");
            const Obj Y(bsl::allocator_arg, &tb, bsl::in_place, k_LONG);

            mX = Y;
            ASSERT(k_LONG == *mX);
            ASSERTV(&ta == mX.get_allocator().mechanism());

            const Obj Z(bsl::allocator_arg, &tb, bsl::unexpect, k_LONG2);
            mX = Z;
            ASSERT(!mX.has_value());
            ASSERT(k_LONG2 == mX.error());
            ASSERTV(&ta == mX.get_allocator().mechanism());
        }

        if (verbose)
            printf("\tcopy assignment, error-state target, allocator-aware\n");
        {
            typedef bsltf::MovableAllocTestType MovableType;
            typedef bsl::expected<MovableType, int> Obj;

            // error -> value
            {
                Obj       mX(bsl::unexpect, 1);
                const Obj Y(bsl::in_place, 5);
                mX = Y;
                ASSERT(mX.has_value());
                ASSERTV(mX->data(), 5 == mX->data());
            }

            // error -> error
            {
                Obj       mX(bsl::unexpect, 1);
                const Obj Y(bsl::unexpect, 7);
                mX = Y;
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 7 == mX.error());
            }
        }

        if (verbose)
            printf("\tmove assignment, allocator-aware\n");
        {
            typedef bsltf::MovableAllocTestType MovableType;
            typedef bsl::expected<MovableType, int> Obj;

            // value -> value
            {
                Obj mX(bsl::in_place, 1);
                Obj mY(bsl::in_place, 5);
                mX = MoveUtil::move(mY);
                ASSERT(mX.has_value());
                ASSERTV(mX->data(), 5 == mX->data());
            }

            // error -> value
            {
                Obj mX(bsl::unexpect, 1);
                Obj mY(bsl::in_place, 5);
                mX = MoveUtil::move(mY);
                ASSERT(mX.has_value());
                ASSERTV(mX->data(), 5 == mX->data());
            }

            // value -> error
            {
                Obj mX(bsl::in_place, 1);
                Obj mY(bsl::unexpect, 7);
                mX = MoveUtil::move(mY);
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 7 == mX.error());
            }

            // error -> error
            {
                Obj mX(bsl::unexpect, 1);
                Obj mY(bsl::unexpect, 7);
                mX = MoveUtil::move(mY);
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 7 == mX.error());
            }
        }

        if (verbose)
            printf("\tassignment from a value, already engaged, "
                   "allocator-aware\n");
        {
            typedef bsltf::MovableAllocTestType MovableType;
            typedef bsl::expected<MovableType, int> Obj;

            Obj mX(bsl::in_place, 1);
            mX = MovableType(9);
            ASSERT(mX.has_value());
            ASSERTV(mX->data(), 9 == mX->data());
        }

        if (verbose)
            printf("\tstate-transition reinit strategies, allocator-aware\n");
        {
            // C-2: `reinitValue`/`reinitError` on the allocator-aware
            // (union-storage) `Expected_Base` dispatch on the same three
            // strategies as the non-allocator-aware one; exercise all three
            // here since the tests above only ever reach strategy 0.

            // Strategy 1: nothrow-move-constructible but not
            // nothrow-constructible from the assigned-from value.  (Not
            // `emplace`: that requires nothrow construction unconditionally,
            // so it can never itself select strategy 1 or 2.)
            {
                typedef bsltf::MovableAllocTestType MovableType;
                bsl::expected<MovableType, int>     mX(bsl::unexpect, 1);
                mX = MovableType(5);
                ASSERT(mX.has_value());
                ASSERTV(mX->data(), 5 == mX->data());
            }

            // Strategy 0 for the error alternative: nothrow-constructible
            // from the assigned-from value.
            {
                typedef bsltf::MovableAllocTestType MovableType;
                bsl::expected<MovableType, int>     mX(bsl::in_place, 1);
                mX = bsl::unexpected<int>(9);
                ASSERT(!mX.has_value());
                ASSERTV(mX.error(), 9 == mX.error());
            }

            // Strategy 2: neither nothrow-constructible from the arguments
            // nor nothrow-move-constructible, so the implementation must
            // stash the error and restore it if constructing the value
            // throws.
            {
                typedef bsl::expected<ThrowingAllocValue, int> Obj;

                // Succeeds.
                {
                    Obj                       mX(bsl::unexpect, 1);
                    const ThrowingAllocValue newValue(5);
                    mX = newValue;
                    ASSERT(mX.has_value());
                    ASSERTV(mX->value(), 5 == mX->value());
                }

                // Throws; the error is restored.
#ifdef BDE_BUILD_TARGET_EXC
                {
                    Obj                       mX(bsl::unexpect, 2);
                    const ThrowingAllocValue newValue(6);

                    ThrowingAllocValue::throwAfter(0);

                    bool caught = false;
                    BSLS_TRY {
                        mX = newValue;
                        ASSERTV("exception not thrown", false);
                    }
                    BSLS_CATCH(const TestException& ex) {
                        caught = true;
                        ASSERTV(ex.d_value, 6 == ex.d_value);
                    }
                    ThrowingAllocValue::neverThrow();

                    ASSERT(caught);
                    ASSERT(!mX.has_value());
                    ASSERTV(mX.error(), 2 == mX.error());
                }
#endif  // BDE_BUILD_TARGET_EXC
            }
        }

        if (verbose)
            printf("\t`unexpected` unextended move keeps the allocator\n");
        {
            // C-5
            typedef bsl::unexpected<bsl::string> Obj;

            Obj original(bsl::allocator_arg, &ta, k_LONG);
            ASSERTV(&ta == original.get_allocator().mechanism());

            bslma::TestAllocatorMonitor dam(&da);

            const Obj moved(MoveUtil::move(original));

            ASSERTV(&ta == moved.get_allocator().mechanism());
            ASSERT(k_LONG == moved.error());
            ASSERT(dam.isTotalSame());  // a true move: nothing allocated
        }

        if (verbose)
            printf("\t`unexpected` extended ctor moves an rvalue\n");
        {
            // C-5: the allocator-extended forwarding constructor must forward
            // its argument, not silently bind it as an lvalue.
            typedef BslmaLifecycleTracker Tracker;

            Tracker::resetCounters();
            {
                bsl::unexpected<Tracker> ue(bsl::allocator_arg,
                                            bsl::allocator<>(&ta),
                                            Tracker(42));

                ASSERTV(ue.error().getValue(), 42 == ue.error().getValue());
                ASSERTV(&ta == ue.error().allocator());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
                ASSERTV(Tracker::numMoveConstructions(),
                        1 == Tracker::numMoveConstructions());
                ASSERTV(Tracker::numCopyConstructions(),
                        0 == Tracker::numCopyConstructions());
#else   // BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
                // Without rvalue references there is nothing to forward:
                // `BSLS_COMPILERFEATURES_FORWARD_REF` is `const T&`, so the
                // temporary binds as a const lvalue and is copied.
                ASSERTV(Tracker::numMoveConstructions(),
                        0 == Tracker::numMoveConstructions());
                ASSERTV(Tracker::numCopyConstructions(),
                        1 == Tracker::numCopyConstructions());
#endif  // BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES else
            }
            Tracker::resetCounters();
        }

        if (verbose) printf("\t`void` specialization\n");
        {
            typedef bsl::expected<void, bsl::string> Obj;

            {
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, bsl::unexpect, k_LONG);
                ASSERT(!X.has_value());
                ASSERT(k_LONG == X.error());
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(dam.isTotalSame());
            }
            {
                const Obj original(bsl::allocator_arg,
                                   &ta,
                                   bsl::unexpect,
                                   k_LONG);
                const Obj copy(original);       // unextended: default alloc
                ASSERTV(&da == copy.get_allocator().mechanism());
                ASSERT(k_LONG == copy.error());
            }
            {
                Obj original(bsl::allocator_arg, &ta, bsl::unexpect, k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj moved(MoveUtil::move(original));
                ASSERTV(&ta == moved.get_allocator().mechanism());
                ASSERT(k_LONG == moved.error());
                ASSERT(dam.isTotalSame());
            }
            {   // extended copy
                const Obj original(bsl::allocator_arg,
                                   &tb,
                                   bsl::unexpect,
                                   k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, original);
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(k_LONG == X.error());
                ASSERT(dam.isTotalSame());
            }
            {   // extended move
                Obj original(bsl::allocator_arg, &tb, bsl::unexpect, k_LONG);
                bslma::TestAllocatorMonitor dam(&da);
                const Obj X(bsl::allocator_arg, &ta, MoveUtil::move(original));
                ASSERTV(&ta == X.get_allocator().mechanism());
                ASSERT(k_LONG == X.error());
                ASSERT(dam.isTotalSame());
            }
        }

        if (verbose) printf("\tallocator-aware error with `void` value\n");
        {
            typedef bsl::expected<void, AllocatingError> Obj;

            bslma::TestAllocatorMonitor dam(&da);

            const Obj X(bsl::allocator_arg, &ta, bsl::unexpect, 42);
            ASSERT(!X.has_value());
            ASSERTV(X.error().value(), 42 == X.error().value());
            ASSERTV(&ta == X.error().allocator());
            ASSERT(dam.isTotalSame());
        }
      } break;
      case 13: {
        // --------------------------------------------------------------------
        // `bsl::expected<void, t_ERROR_TYPE>`
        //
        // Concerns:
        // 1. The `void` specialization provides every operation the primary
        //    template does, except those that name a contained value.
        // 2. `value()` returns `void` and throws when the object holds an
        //    error; `emplace()` takes no arguments and engages the object.
        // 3. The monadic operations accept and produce `void`-valued
        //    callables.
        // 4. The specialization is allocator-aware exactly when its error type
        //    is.
        // 5. The error type need not be default or copy constructible: the
        //    specialization stores it in an `optional`, not a member that
        //    would force either.
        //
        // Plan:
        // 1. Exercise each operation on `bsl::expected<void, E>` for a plain
        //    and an allocator-aware `E`.  (C-1..4)
        // 2. Instantiate `bsl::expected<void, E>` with an `E` that is neither
        //    default nor copy constructible.  (C-5)
        //
        // Testing:
        //   expected<void, E> -- all of the above, where applicable
        //   void emplace();  // `void` specialization
        //   void value() const&;  void value() &&;   // `void` specialization
        //   the monadic operations on `expected<void, E>`
        // --------------------------------------------------------------------

        if (verbose) printf("\n`bsl::expected<void, t_ERROR_TYPE>`"
                            "\n===================================\n");


        if (verbose)
            printf("\nTEST `bsl::expected<void, E>`"
                   "\n=============================\n");

        if (verbose) printf("\tdefault construction\n");
        {
            bsl::expected<void, int> mX;
            ASSERT(mX.has_value());
            ASSERT(static_cast<bool>(mX));

            bsl::expected<void, bsl::string> mY;
            ASSERT(mY.has_value());
            ASSERT(static_cast<bool>(mY));

            // `in_place` also produces the value state
            const bsl::expected<void, int> Z(bsl::in_place);
            ASSERT(Z.has_value());
        }

        if (verbose) printf("\terror-state construction\n");
        {
            const bsl::expected<void, int> X(bsl::unexpect, 42);
            ASSERT(!X.has_value());
            ASSERT(!static_cast<bool>(X));
            ASSERTV(X.error(), 42 == X.error());

            const bsl::unexpected<int>     u(7);
            const bsl::expected<void, int> Y(u);
            ASSERT(!Y.has_value());
            ASSERTV(Y.error(), 7 == Y.error());

            const bsl::expected<void, int> Z(bsl::unexpected<int>(9));
            ASSERT(!Z.has_value());
            ASSERTV(Z.error(), 9 == Z.error());

            const bsl::expected<void, bsl::string> S(bsl::unexpect, 3, 'e');
            ASSERT(!S.has_value());
            ASSERT("eee" == S.error());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
            const bsl::expected<void, bsl::vector<int> > V(bsl::unexpect,
                                                           {1, 2, 3});
            ASSERT(!V.has_value());
            ASSERTV(V.error().size(), 3u == V.error().size());
#endif
        }

        if (verbose) printf("\tcopy and move construction\n");
        {
            typedef bsl::expected<void, bsl::string> Obj;

            const Obj v;
            const Obj e(bsl::unexpect, "an error string that is long enough");

            const Obj vCopy(v);
            ASSERT(vCopy.has_value());

            const Obj eCopy(e);
            ASSERT(!eCopy.has_value());
            ASSERT(e.error() == eCopy.error());

            Obj       eSrc(bsl::unexpect, "another error string, also long");
            const Obj eMove(MoveUtil::move(eSrc));
            ASSERT(!eMove.has_value());
            ASSERT("another error string, also long" == eMove.error());
        }

        if (verbose) printf("\tassignment\n");
        {
            typedef bsl::expected<void, int> Obj;

            Obj mX;
            ASSERT(mX.has_value());

            mX = Obj(bsl::unexpect, 1);
            ASSERT(!mX.has_value());
            ASSERTV(mX.error(), 1 == mX.error());

            const Obj Y;
            mX = Y;
            ASSERT(mX.has_value());

            mX = bsl::unexpected<int>(2);
            ASSERT(!mX.has_value());
            ASSERTV(mX.error(), 2 == mX.error());

            const bsl::unexpected<int> u(3);
            mX = u;
            ASSERT(!mX.has_value());
            ASSERTV(mX.error(), 3 == mX.error());
        }

        if (verbose) printf("\t`emplace()`\n");
        {
            bsl::expected<void, bsl::string> mX(bsl::unexpect, "error");
            ASSERT(!mX.has_value());

            mX.emplace();
            ASSERT(mX.has_value());

            // `emplace` on an already-engaged object is a no-op
            mX.emplace();
            ASSERT(mX.has_value());
        }

        if (verbose) printf("\t`error()` ref-qualifications\n");
        {
            typedef bsl::expected<void, bsl::string> Obj;

            Obj        mX(bsl::unexpect, "the error");
            const Obj& X = mX;

            ASSERT("the error" == mX.error());
            ASSERT("the error" == X.error());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT((bsl::is_same<decltype(mX.error()), bsl::string&>::value));
            ASSERT((bsl::is_same<decltype(X.error()),
                                 const bsl::string&>::value));
            ASSERT((bsl::is_same<decltype(MoveUtil::move(mX).error()),
                                   bsl::string&&>::value));
            ASSERT((bsl::is_same<decltype(MoveUtil::move(X).error()),
                                   const bsl::string&&>::value));

            const bsl::string moved = MoveUtil::move(mX).error();
            ASSERT("the error" == moved);

            // `X` aliases `mX`, whose error was just moved out above, so use
            // a separate object for the `const&&` overload.
            const Obj Y(bsl::unexpect, "another error");
            const bsl::string movedConst = MoveUtil::move(Y).error();
            ASSERT("another error" == movedConst);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }

        if (verbose) printf("\t`operator*`\n");
        {
            // As in the standard, the `void` specialization provides a
            // `const` `operator*` returning `void`, for generic code that
            // dereferences an `expected` of either kind.
            bsl::expected<void, int>                mX;
            const bsl::expected<void, int>&         X = mX;
            const bsl::expected<void, bsl::string>  A;

            *mX;
            *X;
            *A;
#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
            BSLMF_ASSERT((bsl::is_same<void, decltype(*X)>::value));
            BSLMF_ASSERT((bsl::is_same<void, decltype(*A)>::value));
#endif
        }

        if (verbose) printf("\t`value()`\n");
#ifdef BDE_BUILD_TARGET_EXC
        {
            // As in the standard, the `void` specialization provides only the
            // `const&`- and `&&`-qualified overloads, and they return `void`.
            const bsl::expected<void, int> V;
#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
            ASSERT((bsl::is_same<decltype(V.value()), void>::value));
#endif
            V.value();  // does not throw

            bsl::expected<void, int> mV;
            mV.value();
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT((bsl::is_same<decltype(MoveUtil::move(mV).value()),
                                 void>::value));
            MoveUtil::move(mV).value();
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

            const bsl::expected<void, bsl::string> E(bsl::unexpect, "boom");
            bool caught = false;
            BSLS_TRY {
                E.value();
                ASSERTV("exception not thrown", false);
            }
            BSLS_CATCH(const bsl::bad_expected_access<bsl::string>& ex) {
                caught = true;
                ASSERT("boom" == ex.error());
            }
            ASSERT(caught);

            caught = false;
            BSLS_TRY {
                bsl::expected<void, bsl::string>(bsl::unexpect, "bang")
                                                                   .value();
                ASSERTV("exception not thrown", false);
            }
            BSLS_CATCH(const bsl::bad_expected_access<bsl::string>& ex) {
                caught = true;
                ASSERT("bang" == ex.error());
            }
            ASSERT(caught);

            // `bsl::bad_expected_access<void>` is the base of every
            // `bad_expected_access<E>`, so it can be caught generically.
            caught = false;
            BSLS_TRY {
                bsl::expected<void, int>(bsl::unexpect, 1).value();
            }
            BSLS_CATCH(const bsl::bad_expected_access<void>& ex) {
                caught = true;
                ASSERT(0 == strcmp("Bad expected access", ex.what()));
            }
            ASSERT(caught);

            // const& overload, non-allocator-aware error type
            {
                const bsl::expected<void, int> ce(bsl::unexpect, 13);
                bool                           threw = false;
                BSLS_TRY {
                    ce.value();
                }
                BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
                    threw = true;
                    ASSERT(13 == ex.error());
                }
                ASSERT(threw);
            }
        }
#endif  // BDE_BUILD_TARGET_EXC

        if (verbose) printf("\t`error_or()`\n");
        {
            const bsl::expected<void, int> v;
            const bsl::expected<void, int> e(bsl::unexpect, 42);

            ASSERTV(v.error_or(7), 7 == v.error_or(7));
            ASSERTV(e.error_or(7), 42 == e.error_or(7));

            ASSERT((42 == bsl::expected<void, int>(bsl::unexpect, 42)
                                                             .error_or(7)));

            // && overload, engaged state
            ASSERT((7 == bsl::expected<void, int>().error_or(7)));
        }

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
        // The monadic operations can only change the value or error type when
        // the return type can be deduced, which needs C++17; before that each
        // is pinned to this `expected` instantiation.  See {Pre-C++20
        // Differences}.
        if (verbose) printf("\t`and_then`\n");
        {
            typedef bsl::expected<void, int> Obj;

            // the callable takes no argument for a `void` value type
            auto toInt = []() { return bsl::expected<int, int>(5); };

            {
                Obj        mX;
                const auto r = mX.and_then(toInt);
                ASSERT(r.has_value());
                ASSERTV(*r, 5 == *r);
            }
            {
                Obj        mX(bsl::unexpect, 3);
                const auto r = mX.and_then(toInt);
                ASSERT(!r.has_value());
                ASSERTV(r.error(), 3 == r.error());
            }
            {
                const Obj  X;
                const auto r = X.and_then(toInt);
                ASSERT(r.has_value());
            }
            {
                const auto r = Obj().and_then(toInt);
                ASSERT(r.has_value());
            }
        }

        if (verbose) printf("\t`or_else`\n");
        {
            typedef bsl::expected<void, int> Obj;

            auto recover = [](int e) {
                return e > 0 ? bsl::expected<void, int>()
                             : bsl::expected<void, int>(bsl::unexpect, -1);
            };

            {
                Obj        mX;
                const auto r = mX.or_else(recover);
                ASSERT(r.has_value());
            }
            {
                Obj        mX(bsl::unexpect, 1);
                const auto r = mX.or_else(recover);
                ASSERT(r.has_value());
            }
            {
                Obj        mX(bsl::unexpect, -5);
                const auto r = mX.or_else(recover);
                ASSERT(!r.has_value());
                ASSERTV(r.error(), -1 == r.error());
            }
        }

        if (verbose) printf("\t`transform`\n");
        {
            typedef bsl::expected<void, int> Obj;

            auto makeInt = []() { return 11; };

            {
                Obj        mX;
                const auto r = mX.transform(makeInt);
                ASSERT((bsl::is_same<decltype(r),
                                       const bsl::expected<int,
                                                           int> >::value));
                ASSERT(r.has_value());
                ASSERTV(*r, 11 == *r);
            }
            {
                Obj        mX(bsl::unexpect, 4);
                const auto r = mX.transform(makeInt);
                ASSERT(!r.has_value());
                ASSERTV(r.error(), 4 == r.error());
            }

            // a `void`-returning callable yields `expected<void, E>`
            int  sideEffect = 0;
            auto doNothing  = [&sideEffect]() { ++sideEffect; };
            {
                Obj        mX;
                const auto r = mX.transform(doNothing);
                ASSERT((bsl::is_same<decltype(r),
                                       const bsl::expected<void,
                                                           int> >::value));
                ASSERT(r.has_value());
                ASSERTV(sideEffect, 1 == sideEffect);
            }
            {
                Obj        mX(bsl::unexpect, 4);
                const auto r = mX.transform(doNothing);
                ASSERT(!r.has_value());
                ASSERTV(sideEffect, 1 == sideEffect);  // not invoked
            }
        }

        if (verbose) printf("\t`transform` from non-`void` to `void`\n");
        {
            // C-3: a `void`-returning callable applied to a non-`void`
            // `expected` also has to produce `expected<void, E>`, which
            // requires `expected<void, E>` to be default constructible.
            int  sum      = 0;
            auto accum    = [&sum](int v) { sum += v; };

            bsl::expected<int, int> mX(7);
            const auto              r = mX.transform(accum);
            ASSERT((bsl::is_same<decltype(r),
                                   const bsl::expected<void, int> >::value));
            ASSERT(r.has_value());
            ASSERTV(sum, 7 == sum);
        }

        if (verbose) printf("\t`transform_error`\n");
        {
            typedef bsl::expected<void, int> Obj;

            auto negate = [](int e) { return -e; };

            {
                Obj        mX;
                const auto r = mX.transform_error(negate);
                ASSERT((bsl::is_same<decltype(r),
                                       const bsl::expected<void,
                                                           int> >::value));
                ASSERT(r.has_value());
            }
            {
                Obj        mX(bsl::unexpect, 6);
                const auto r = mX.transform_error(negate);
                ASSERT(!r.has_value());
                ASSERTV(r.error(), -6 == r.error());
            }
        }

        if (verbose)
            printf("\terror type need not be default constructible\n");
        {
            // C-5
            typedef bsl::expected<void, MoveOnlyError> Obj;

            ASSERT(!(std::is_default_constructible<MoveOnlyError>::value));
            ASSERT(!(std::is_copy_constructible<MoveOnlyError>::value));

            Obj mX;
            ASSERT(mX.has_value());

            Obj mY(bsl::unexpect, 42);
            ASSERT(!mY.has_value());
            ASSERTV(mY.error().value(), 42 == mY.error().value());

            Obj mZ(MoveUtil::move(mY));
            ASSERT(!mZ.has_value());
            ASSERTV(mZ.error().value(), 42 == mZ.error().value());

            mX = MoveUtil::move(mZ);
            ASSERT(!mX.has_value());
            ASSERTV(mX.error().value(), 42 == mX.error().value());

            mX.emplace();
            ASSERT(mX.has_value());
        }
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY


        if (verbose) printf("\tallocator-aware error type\n");
        {
            typedef bsl::expected<void, bsl::string> Obj;

            bslma::TestAllocator ta("void-aa", veryVeryVeryVerbose);

            const Obj X(bsl::allocator_arg, &ta, bsl::unexpect, "an error");
            ASSERT(!X.has_value());
            ASSERT("an error" == X.error());
            ASSERTV(&ta == X.get_allocator().mechanism());

            const Obj Y(bsl::allocator_arg, &ta);
            ASSERT(Y.has_value());
            ASSERTV(&ta == Y.get_allocator().mechanism());

            ASSERT((bslma::UsesBslmaAllocator<Obj>::value));
            ASSERT(!(bslma::UsesBslmaAllocator<
                                        bsl::expected<void, int> >::value));
        }

        if (verbose) printf("\tconverting construction\n");
        {
            const bsl::expected<void, int>  src(bsl::unexpect, 5);
            const bsl::expected<void, long> dst(src);
            ASSERT(!dst.has_value());
            ASSERTV(dst.error(), 5L == dst.error());

            const bsl::expected<void, int>  srcValue;
            const bsl::expected<void, long> dstValue(srcValue);
            ASSERT(dstValue.has_value());

            bsl::expected<void, int>        srcMove(bsl::unexpect, 7);
            const bsl::expected<void, long> dstMove(MoveUtil::move(srcMove));
            ASSERT(!dstMove.has_value());
            ASSERTV(dstMove.error(), 7L == dstMove.error());
        }
      } break;
      case 12: {
        // --------------------------------------------------------------------
        // MONADIC OPERATIONS
        //
        // Concerns:
        // 1. `and_then` invokes the callable when the object holds a value and
        //    propagates the error otherwise.
        // 2. `or_else` invokes the callable when the object holds an error and
        //    propagates the value otherwise.
        // 3. `transform` applies the callable to the contained value and wraps
        //    the result; `transform_error` does the same for the error.
        // 4. Each has four ref-qualified overloads, and the rvalue ones move
        //    the alternative into the callable.
        // 5. Before C++17 the return type is fixed rather than deduced, so
        //    each operation returns the very `expected` it was called on.
        //    The operations still work.
        // 6. A call written to that narrower contract keeps working when the
        //    same source is compiled as C++17 or newer.
        // 7. The rvalue overloads need the error only to be movable, not
        //    copyable.
        // 8. From C++17, an overload that cannot construct the alternative it
        //    propagates does not participate in overload resolution, so a
        //    generic caller can detect it.  A `void` value propagates
        //    nothing.
        // 9. When neither alternative of the result is allocator-aware,
        //    `transform` and `transform_error` initialize it directly from
        //    the call, for a `void` value too: the callable runs, a greedy
        //    constructor sees nothing else, and nothing is moved.
        //
        // Plan:
        // 1. Call each operation on objects in both states, with callables
        //    chosen so that the result distinguishes "invoked" from
        //    "propagated".  (C-1..3)
        // 2. Repeat through `const` and non-`const` lvalues and rvalues.
        //    (C-4)
        // 3. Repeat the same calls in a second body, with callables that do
        //    not change the type and are written as functors rather than
        //    lambdas.  Compile and run that body in *every* language mode,
        //    not only before C++17.  (C-5..6)
        // 4. In that second body, call each operation on an rvalue and, using
        //    `LifecycleTracker`'s copy/move counters, verify the contained
        //    value or error reaches the callable by move, never by copy.
        //    (C-4)
        // 5. Call each operation on rvalues, in both states, with a move-only
        //    error type.  (C-7)
        // 6. Detect each operation on `const` and non-`const` lvalues and
        //    rvalues whose propagated alternative is move-only, allocator-
        //    aware or not, and on a `void` value.  (C-8)
        // 7. Call each transform, in every reference category and from a
        //    `void` and a `const void` value, with a callable returning an
        //    immovable result with a greedy constructor, and with one
        //    counting moves.  (C-9)
        //
        // Testing:
        //   auto and_then(F&&);  (four ref-qualified overloads)
        //   auto or_else(F&&);   (four ref-qualified overloads)
        //   auto transform(F&&); (four ref-qualified overloads)
        //   auto transform_error(F&&); (four ref-qualified overloads)
        //   the pre-C++17 monadic operations, whose return type is fixed
        //   CONCERN: a pre-C++17 monadic call still works in C++17 and later
        // --------------------------------------------------------------------

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
        if (verbose) printf("\nMONADIC OPERATIONS"
                            "\n==================\n");

        // C-1: `and_then()`
        {
            if (verbose)
                printf("\tand_then()\n");

            auto doubleIt = [](int v) -> bsl::expected<int, int> {
                return v * 2;
            };

            // Invokes function when engaged
            {
                bsl::expected<int, int> e(21);
                auto result = e.and_then(doubleIt);
                ASSERT(result.has_value());
                ASSERTV(*result, 42 == *result);
            }

            // Propagates error when in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                auto result = e.and_then(doubleIt);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 99 == result.error());
            }

            // const& overload
            {
                const bsl::expected<int, int> e(10);
                auto result = e.and_then(doubleIt);
                ASSERT(result.has_value());
                ASSERTV(*result, 20 == *result);
            }

            // const& overload, error state
            {
                const bsl::expected<int, int> e(bsl::unexpect, 7);
                auto result = e.and_then(doubleIt);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 7 == result.error());
            }

            // && overload
            {
                auto result =
                    bsl::expected<int, int>(5).and_then(doubleIt);
                ASSERT(result.has_value());
                ASSERTV(*result, 10 == *result);
            }

            // && overload, error state
            {
                auto result = bsl::expected<int, int>(bsl::unexpect, 8)
                                  .and_then(doubleIt);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 8 == result.error());
            }
        }

        // C-2: `or_else()`
        {
            if (verbose)
                printf("\tor_else()\n");

            auto fixError =
                [](int) -> bsl::expected<int, int> { return 0; };

            // Invokes function when in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                auto result = e.or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 0 == *result);
            }

            // Propagates value when engaged
            {
                bsl::expected<int, int> e(42);
                auto result = e.or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 42 == *result);
            }

            // const& overload on error
            {
                const bsl::expected<int, int> e(bsl::unexpect, 1);
                auto result = e.or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 0 == *result);
            }

            // const& overload, engaged state
            {
                const bsl::expected<int, int> e(17);
                auto result = e.or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 17 == *result);
            }

            // && overload on error
            {
                auto result = bsl::expected<int, int>(bsl::unexpect, 1)
                                  .or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 0 == *result);
            }

            // && overload, engaged state
            {
                auto result =
                    bsl::expected<int, int>(23).or_else(fixError);
                ASSERT(result.has_value());
                ASSERTV(*result, 23 == *result);
            }
        }

        // C-3: `transform()`
        {
            if (verbose)
                printf("\ttransform()\n");

            auto triple = [](int v) { return v * 3; };

            // Applies function when engaged
            {
                bsl::expected<int, int> e(10);
                auto result = e.transform(triple);
                ASSERT(result.has_value());
                ASSERTV(*result, 30 == *result);
            }

            // Propagates error when in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                auto result = e.transform(triple);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 99 == result.error());
            }

            // const& overload
            {
                const bsl::expected<int, int> e(7);
                auto result = e.transform(triple);
                ASSERT(result.has_value());
                ASSERTV(*result, 21 == *result);
            }

            // const& overload, error state
            {
                const bsl::expected<int, int> e(bsl::unexpect, 9);
                auto result = e.transform(triple);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 9 == result.error());
            }

            // && overload
            {
                auto result =
                    bsl::expected<int, int>(4).transform(triple);
                ASSERT(result.has_value());
                ASSERTV(*result, 12 == *result);
            }

            // && overload, error state
            {
                auto result = bsl::expected<int, int>(bsl::unexpect, 11)
                                  .transform(triple);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), 11 == result.error());
            }
        }

        // C-3: `transform_error()`
        {
            if (verbose)
                printf("\ttransform_error()\n");

            auto negate = [](int e) { return -e; };

            // Applies function when in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 42);
                auto result = e.transform_error(negate);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), -42 == result.error());
            }

            // Propagates value when engaged
            {
                bsl::expected<int, int> e(10);
                auto result = e.transform_error(negate);
                ASSERT(result.has_value());
                ASSERTV(*result, 10 == *result);
            }

            // const& overload
            {
                const bsl::expected<int, int> e(bsl::unexpect, 5);
                auto result = e.transform_error(negate);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), -5 == result.error());
            }

            // const& overload, engaged state
            {
                const bsl::expected<int, int> e(13);
                auto result = e.transform_error(negate);
                ASSERT(result.has_value());
                ASSERTV(*result, 13 == *result);
            }

            // && overload
            {
                auto result =
                    bsl::expected<int, int>(bsl::unexpect, 3)
                        .transform_error(negate);
                ASSERT(!result.has_value());
                ASSERTV(result.error(), -3 == result.error());
            }

            // && overload, engaged state
            {
                auto result =
                    bsl::expected<int, int>(19).transform_error(negate);
                ASSERT(result.has_value());
                ASSERTV(*result, 19 == *result);
            }
        }
#endif  // BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY

        // The rest of this case is written in the subset every language mode
        // provides: functors rather than lambdas, and callables that do not
        // change the type, which is all the pre-C++17 form of these
        // operations allows.  It runs in every mode, not only before C++17.
        // Code written to the narrower contract must keep working when it is
        // later compiled as C++17 or newer.

        if (verbose) printf("\nMONADIC OPERATIONS (C++03 subset)"
                            "\n=================================\n");

        typedef bsl::expected<int, int> Obj;

        if (verbose) printf("\tand_then()\n");
        {
            Obj engaged(21);
            Obj r = engaged.and_then(DoubleIt());
            ASSERT(r.has_value());
            ASSERTV(*r, 42 == *r);

            Obj failed(bsl::unexpect, 99);
            Obj r2 = failed.and_then(DoubleIt());
            ASSERT(!r2.has_value());
            ASSERTV(r2.error(), 99 == r2.error());

            const Obj& ENGAGED = engaged;
            Obj        r3      = ENGAGED.and_then(DoubleIt());
            ASSERTV(*r3, 42 == *r3);
        }

        if (verbose) printf("\tor_else()\n");
        {
            Obj failed(bsl::unexpect, 7);
            Obj r = failed.or_else(Rescue());
            ASSERT(r.has_value());
            ASSERTV(*r, 0 == *r);

            Obj engaged(5);
            Obj r2 = engaged.or_else(Rescue());
            ASSERT(r2.has_value());
            ASSERTV(*r2, 5 == *r2);
        }

        if (verbose) printf("\ttransform()\n");
        {
            Obj engaged(4);
            Obj r = engaged.transform(Triple());
            ASSERT(r.has_value());
            ASSERTV(*r, 12 == *r);

            Obj failed(bsl::unexpect, 8);
            Obj r2 = failed.transform(Triple());
            ASSERT(!r2.has_value());
            ASSERTV(r2.error(), 8 == r2.error());
        }

        if (verbose) printf("\ttransform_error()\n");
        {
            Obj failed(bsl::unexpect, 5);
            Obj r = failed.transform_error(Negate());
            ASSERT(!r.has_value());
            ASSERTV(r.error(), -5 == r.error());

            Obj engaged(10);
            Obj r2 = engaged.transform_error(Negate());
            ASSERT(r2.has_value());
            ASSERTV(*r2, 10 == *r2);
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        // C-4: the rvalue-qualified overloads move, not copy.
        if (verbose)
            printf("\trvalue-qualified overloads move, not copy\n");
        {
            typedef bsl::expected<LifecycleTracker, int> ValueObj;
            typedef bsl::expected<int, LifecycleTracker> ErrorObj;

            LifecycleTracker::resetCounters();
            {
                ValueObj engaged(bsl::in_place, LifecycleTracker(7));
                LifecycleTracker::resetCounters();
                ValueObj r = MoveUtil::move(engaged).and_then(
                                                          TrackerAndThen());
                ASSERT(r.has_value());
                ASSERTV(r->getValue(), 7 == r->getValue());
            }
            ASSERTV(LifecycleTracker::numMoveConstructions(),
                    0 < LifecycleTracker::numMoveConstructions());
            ASSERTV(LifecycleTracker::numCopyConstructions(),
                    0 == LifecycleTracker::numCopyConstructions());

            LifecycleTracker::resetCounters();
            {
                ValueObj engaged(bsl::in_place, LifecycleTracker(9));
                LifecycleTracker::resetCounters();
                ValueObj r = MoveUtil::move(engaged).transform(
                                                        TrackerTransform());
                ASSERT(r.has_value());
                ASSERTV(r->getValue(), 9 == r->getValue());
            }
            ASSERTV(LifecycleTracker::numMoveConstructions(),
                    0 < LifecycleTracker::numMoveConstructions());
            ASSERTV(LifecycleTracker::numCopyConstructions(),
                    0 == LifecycleTracker::numCopyConstructions());

            LifecycleTracker::resetCounters();
            {
                ErrorObj failed(bsl::unexpect, LifecycleTracker(13));
                LifecycleTracker::resetCounters();
                ErrorObj r = MoveUtil::move(failed).or_else(
                                                             TrackerOrElse());
                ASSERT(r.has_value());
            }
            ASSERTV(LifecycleTracker::numMoveConstructions(),
                    0 < LifecycleTracker::numMoveConstructions());
            ASSERTV(LifecycleTracker::numCopyConstructions(),
                    0 == LifecycleTracker::numCopyConstructions());

            LifecycleTracker::resetCounters();
            {
                ErrorObj failed(bsl::unexpect, LifecycleTracker(17));
                LifecycleTracker::resetCounters();
                ErrorObj r = MoveUtil::move(failed).transform_error(
                                                    TrackerTransformError());
                ASSERT(!r.has_value());
                ASSERTV(r.error().getValue(), 17 == r.error().getValue());
            }
            ASSERTV(LifecycleTracker::numMoveConstructions(),
                    0 < LifecycleTracker::numMoveConstructions());
            ASSERTV(LifecycleTracker::numCopyConstructions(),
                    0 == LifecycleTracker::numCopyConstructions());
        }

        // C-7: the rvalue overloads with a move-only error
        {
            if (verbose)
                printf("\tRvalue operations with a move-only error\n");

            typedef bsltf::MoveOnlyAllocTestType MoveOnly;
            typedef bsl::expected<int, MoveOnly> Obj;

            const auto andThen = [](int&& v) -> Obj { return Obj(v + 10); };
            const auto orElse  = [](MoveOnly&& e) -> Obj {
                return Obj(bsl::unexpect, std::move(e));
            };
            const auto transform      = [](int&& v) -> int { return v + 10; };
            const auto transformError = [](MoveOnly&& e) -> MoveOnly {
                return std::move(e);
            };

            for (int hasValue = 0; hasValue < 2; ++hasValue) {
                // Return an object in the state `hasValue` selects.
                const auto make = [hasValue]() -> Obj {
                    return hasValue ? Obj(1) : Obj(bsl::unexpect, 2);
                };

                Obj a = make();
                Obj r = std::move(a).and_then(andThen);
                ASSERTV(hasValue, hasValue ? 11 == *r : 2 == r.error().data());

                Obj b = make();
                r = std::move(b).or_else(orElse);
                ASSERTV(hasValue, hasValue ? 1 == *r : 2 == r.error().data());

                Obj c = make();
                r = std::move(c).transform(transform);
                ASSERTV(hasValue, hasValue ? 11 == *r : 2 == r.error().data());

                Obj d = make();
                r = std::move(d).transform_error(transformError);
                ASSERTV(hasValue, hasValue ? 1 == *r : 2 == r.error().data());
            }
        }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
        if (verbose) printf("\tpropagation constraints\n");
        {
            // An operation that would copy a move-only propagated alternative
            // does not participate in overload resolution, so a generic
            // caller detects it as unavailable.  The rvalue overloads move,
            // and remain.  A `void` value propagates nothing, so `or_else`
            // and `transform_error` stay available on its lvalues.

            testPropagationConstraints<MoveOnlyError>();
            testPropagationConstraints<bsltf::MoveOnlyAllocTestType>();
        }
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY
        if (verbose) printf("\tresults initialized from the call\n");
        {
            // As the standard requires, `transform` and `transform_error`
            // initialize the result directly from the callable's prvalue
            // when the result is stored in a union (neither type
            // allocator-aware): the callable always runs, a greedy
            // constructor never sees anything else, nothing is moved, and
            // the result need not be movable.  Check each reference
            // category, and a `void` input.
            int        calls = 0;
            const auto greedy = [&calls](int x) {
                ++calls;
                return GreedyResult(x + 1);
            };
            const auto greedyVoid = [&calls]() {
                ++calls;
                return GreedyResult(9);
            };

            bsl::expected<int, int>       mX(4);
            const bsl::expected<int, int> X(4);

            auto r1 = mX.transform(greedy);
            auto r2 = X.transform(greedy);
            auto r3 = MoveUtil::move(mX).transform(greedy);
            auto r4 = MoveUtil::move(X).transform(greedy);
            ASSERTV(r1->d_value, 5 == r1->d_value && 5 == r2->d_value);
            ASSERTV(r3->d_value, 5 == r3->d_value && 5 == r4->d_value);

            bsl::expected<void, int>       mV;
            const bsl::expected<void, int> V;

            auto v1 = mV.transform(greedyVoid);
            auto v2 = V.transform(greedyVoid);
            auto v3 = MoveUtil::move(mV).transform(greedyVoid);
            auto v4 = MoveUtil::move(V).transform(greedyVoid);
            ASSERTV(v1->d_value, 9 == v1->d_value && 9 == v2->d_value);
            ASSERTV(v3->d_value, 9 == v3->d_value && 9 == v4->d_value);

            bsl::expected<int, int>       mE(bsl::unexpect, 6);
            const bsl::expected<int, int> E(bsl::unexpect, 6);

            auto e1 = mE.transform_error(greedy);
            auto e2 = E.transform_error(greedy);
            auto e3 = MoveUtil::move(mE).transform_error(greedy);
            auto e4 = MoveUtil::move(E).transform_error(greedy);
            ASSERTV(e1.error().d_value, 7 == e1.error().d_value);
            ASSERTV(e2.error().d_value, 7 == e2.error().d_value);
            ASSERTV(e3.error().d_value, 7 == e3.error().d_value);
            ASSERTV(e4.error().d_value, 7 == e4.error().d_value);

            bsl::expected<void, int>             mVE(bsl::unexpect, 6);
            const bsl::expected<void, int>       VE(bsl::unexpect, 6);
            const bsl::expected<const void, int> CVE(bsl::unexpect, 6);

            auto w1 = mVE.transform_error(greedy);
            auto w2 = VE.transform_error(greedy);
            auto w3 = MoveUtil::move(mVE).transform_error(greedy);
            auto w4 = MoveUtil::move(VE).transform_error(greedy);
            auto w5 = CVE.transform_error(greedy);
            ASSERTV(w1.error().d_value, 7 == w1.error().d_value);
            ASSERTV(w2.error().d_value, 7 == w2.error().d_value);
            ASSERTV(w3.error().d_value, 7 == w3.error().d_value);
            ASSERTV(w4.error().d_value, 7 == w4.error().d_value);
            ASSERTV(w5.error().d_value, 7 == w5.error().d_value);

            ASSERTV(calls, 17 == calls);

            const auto counted = [](int x) { return MoveCountedResult(x); };

            MoveCountedResult::s_moves = 0;
            auto m1 = X.transform(counted);
            auto m2 = E.transform_error(counted);
            auto m3 = V.transform([]() { return MoveCountedResult(3); });
            auto m4 = VE.transform_error(counted);
            ASSERT(4 == m1->d_value && 6 == m2.error().d_value);
            ASSERT(3 == m3->d_value && 6 == m4.error().d_value);
            ASSERTV(MoveCountedResult::s_moves,
                    0 == MoveCountedResult::s_moves);
        }

        if (verbose) printf("\tresults moved into other storage\n");
        {
            // A `bsl::variant` or `bsl::optional` cannot initialize its
            // alternative from a call, so when either type is
            // allocator-aware the result is moved into place once.  The
            // callable still runs, and a greedy constructor is passed only
            // the result, so it is not chosen.
            int        calls = 0;
            const auto greedy = [&calls](int x) {
                ++calls;
                return MovableGreedy(x + 1);
            };

            bsl::expected<int, bsl::string> mS(4);
            auto s1 = mS.transform(greedy);
            ASSERTV(s1->d_value, 5 == s1->d_value);

            bsl::expected<bsl::string, int> mSE(bsl::unexpect, 6);
            auto se = mSE.transform_error(greedy);
            ASSERTV(se.error().d_value, 7 == se.error().d_value);

            ASSERTV(calls, 2 == calls);
        }
#endif
      } break;
      case 11: {
        // --------------------------------------------------------------------
        // CONVERTING CONSTRUCTORS
        //
        // Concerns:
        // 1. An `expected<T, E>` can be constructed from an `expected<U, G>`
        //    when `U` converts to `T` and `G` converts to `E`.
        // 2. The engaged alternative of the source determines that of the
        //    result, and the contained object is converted on the way in.
        // 3. Both the lvalue and the rvalue form work.
        // 4. The rvalue forms, and the constructors from an `unexpected<G>`
        //    rvalue, move from the source rather than copy it, with and
        //    without an allocator, for a `void` value too.  The rvalue forms
        //    need `G` only to be movable.
        //
        // Plan:
        // 1. Construct `expected<short, int>` objects in both states and use
        //    them to initialize `expected<int, long>` objects, from lvalues
        //    and from rvalues.  (C-1..3)
        // 2. Verify `has_value()`, `value()`, and `error()` in each case.
        //    (C-2)
        // 3. Construct `expected` objects from rvalue `expected<U, G>` and
        //    `unexpected<G>` objects holding a `bsltf::MovableTestType` or
        //    `bsltf::MovableAllocTestType`, and verify that the source was
        //    moved from.  Repeat from an `expected<U, G>` whose `G` is
        //    move-only.  (C-4)
        //
        // Testing:
        //   template <class U, class G> expected(const expected<U, G>&);
        //   template <class U, class G> expected(expected<U, G>&&);
        //   template <class G> expected(unexpected<G>&&);
        //   expected(allocator_arg_t, alloc, expected<U, G>&&);
        //   expected(allocator_arg_t, alloc, unexpected<G>&&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONVERTING CONSTRUCTORS"
                            "\n=======================\n");

        // C-1..3: converting construction from `expected<U, G>`
        {
            if (verbose)
                printf("\tConverting construction from expected<U,G>\n");

            // From const lvalue
            {
                bsl::expected<int, int> e1(42);
                bsl::expected<long, long> e2(e1);
                ASSERT(e2.has_value());
                ASSERTV(*e2, 42L == *e2);
            }

            // From const lvalue in error state
            {
                bsl::expected<int, int> e1(bsl::unexpect, 99);
                bsl::expected<long, long> e2(e1);
                ASSERT(!e2.has_value());
                ASSERTV(e2.error(), 99L == e2.error());
            }

            // From rvalue
            {
                bsl::expected<int, int> e1(42);
                bsl::expected<long, long> e2(MoveUtil::move(e1));
                ASSERT(e2.has_value());
                ASSERTV(*e2, 42L == *e2);
            }

            // From rvalue in error state
            {
                bsl::expected<int, int> e1(bsl::unexpect, 99);
                bsl::expected<long, long> e2(MoveUtil::move(e1));
                ASSERT(!e2.has_value());
                ASSERTV(e2.error(), 99L == e2.error());
            }
        }

        // C-4: an rvalue source is moved from, not copied
        {
            if (verbose)
                printf("\tRvalue sources are moved from\n");

            typedef bsltf::MovableTestType      MT;
            typedef bsltf::MovableAllocTestType MAT;
            typedef bsltf::MoveState            MS;

            bslma::TestAllocator ta("converting", veryVeryVeryVerbose);

            // From an `unexpected<G>` rvalue
            {
                bsl::unexpected<MT>    u(bsl::in_place, 1);
                bsl::expected<int, MT> e(MoveUtil::move(u));
                ASSERTV(e.error().data(), 1 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::unexpected<MT>     u(bsl::in_place, 2);
                bsl::expected<void, MT> e(MoveUtil::move(u));
                ASSERTV(e.error().data(), 2 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::unexpected<MAT>    u(bsl::allocator_arg,
                                          &ta,
                                          bsl::in_place,
                                          3);
                bsl::expected<int, MAT> e(bsl::allocator_arg,
                                          &ta,
                                          MoveUtil::move(u));
                ASSERTV(e.error().data(), 3 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::unexpected<MAT>     u(bsl::allocator_arg,
                                           &ta,
                                           bsl::in_place,
                                           4);
                bsl::expected<void, MAT> e(bsl::allocator_arg,
                                           &ta,
                                           MoveUtil::move(u));
                ASSERTV(e.error().data(), 4 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }

            // From an `expected<U, G>` rvalue, in each state
            {
                bsl::expected<MT, int>  s(bsl::in_place, 5);
                bsl::expected<MT, long> e(MoveUtil::move(s));
                ASSERTV(e->data(), 5 == e->data());
                ASSERT(MS::e_MOVED == s->movedFrom());
            }
            {
                bsl::expected<int, MT>  s(bsl::unexpect, 6);
                bsl::expected<long, MT> e(MoveUtil::move(s));
                ASSERTV(e.error().data(), 6 == e.error().data());
                ASSERT(MS::e_MOVED == s.error().movedFrom());
            }
            {
                bsl::expected<MAT, int>  s(bsl::allocator_arg,
                                           &ta,
                                           bsl::in_place,
                                           7);
                bsl::expected<MAT, long> e(bsl::allocator_arg,
                                           &ta,
                                           MoveUtil::move(s));
                ASSERTV(e->data(), 7 == e->data());
                ASSERT(MS::e_MOVED == s->movedFrom());
            }
            {
                bsl::expected<int, MAT>  s(bsl::allocator_arg,
                                           &ta,
                                           bsl::unexpect,
                                           8);
                bsl::expected<long, MAT> e(bsl::allocator_arg,
                                           &ta,
                                           MoveUtil::move(s));
                ASSERTV(e.error().data(), 8 == e.error().data());
                ASSERT(MS::e_MOVED == s.error().movedFrom());
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
            // From an `expected<U, G>` rvalue whose `G` is move-only
            {
                typedef bsltf::MoveOnlyAllocTestType MoveOnly;

                bsl::expected<int, MoveOnly>  s(9);
                bsl::expected<long, MoveOnly> e(MoveUtil::move(s));
                ASSERTV(*e, 9L == *e);

                bsl::expected<int, MoveOnly>  t(bsl::unexpect, 10);
                bsl::expected<long, MoveOnly> f(bsl::allocator_arg,
                                                &ta,
                                                MoveUtil::move(t));
                ASSERTV(f.error().data(), 10 == f.error().data());
            }
#endif
        }


        if (verbose)
            printf("\nCONVERTING CONSTRUCTORS TEST\n"
                   "===========================\n");

        // Value state, lvalue source
        bsl::expected<short, int> sourceValue(static_cast<short>(5));
        bsl::expected<int, long>  destFromLvalue(sourceValue);

        ASSERT(sourceValue.has_value());
        ASSERT(destFromLvalue.has_value());
        ASSERT(destFromLvalue.value() == 5);

        // Error state, lvalue source
        bsl::expected<short, int> sourceError(bsl::unexpect, 7);
        bsl::expected<int, long>  destErrorFromLvalue(sourceError);

        ASSERT(!sourceError.has_value());
        ASSERT(!destErrorFromLvalue.has_value());
        ASSERT(destErrorFromLvalue.error() == 7L);

        // Value state, rvalue source
        bsl::expected<int, long> destFromRvalue(
                             bsl::expected<short, int>(static_cast<short>(9)));

        ASSERT(destFromRvalue.has_value());
        ASSERT(destFromRvalue.value() == 9);

        // Error state, rvalue source
        bsl::expected<int, long> destErrorFromRvalue(
                                 bsl::expected<short, int>(bsl::unexpect, 11));

        ASSERT(!destErrorFromRvalue.has_value());
        ASSERT(destErrorFromRvalue.error() == 11L);
      } break;
      case 10: {
        // --------------------------------------------------------------------
        // BDEX STREAMING: not applicable
        //
        // Concerns:
        // 1. `bsl::expected` is a standard type, is not `bslx`-aware, and
        //    provides no externalization support.
        //
        // Plan:
        // 1. There is nothing to test.  (C-1)
        //
        // Testing:
        //   BDEX STREAMING: not applicable
        // --------------------------------------------------------------------

        if (verbose) printf("\nBDEX STREAMING: not applicable"
                            "\n==============================\n");
      } break;
      case 9: {
        // --------------------------------------------------------------------
        // COPY- AND MOVE-ASSIGNMENT OPERATORS
        //
        // Concerns:
        // 1. Copy assignment gives the target the state and contained
        //    alternative of the source, leaving the source unchanged.
        // 2. Move assignment does the same, moving rather than copying.
        // 3. Both work across every combination of the source's and target's
        //    engaged alternative.
        // 4. An `expected` can be assigned from a value of type `T` and from
        //    an `unexpected<G>`, in either state.  From C++11 it can be
        //    assigned from a braced list, which initializes a `T`.
        // 5. Each returns a reference to the target.
        // 6. Self-assignment, copy and move, leaves the object unchanged.
        // 7. Assignment from an `unexpected<G>` rvalue moves from it rather
        //    than copy it, in either state, for a `void` value too.
        // 8. In C++20, if an alternative's moves are deleted but its copies
        //    are not, move assignment and move construction of the `expected`
        //    fall back to copying, as they do for the alternative itself.
        //
        // Plan:
        // 1. Copy- and move-assign between objects in each of the four state
        //    combinations and verify the result and the returned reference.
        //    (C-1..3, C-5)
        // 2. Assign from a `T`, from a braced list, and from a `const`
        //    lvalue and an rvalue `unexpected<G>`, in both states.  (C-4)
        // 3. Copy- and move-assign an object to itself, in both states, and
        //    verify it is unchanged.  (C-6)
        // 4. Assign an rvalue `unexpected<bsltf::MovableTestType>` to objects
        //    in both states, and verify that the source was moved from.
        //    (C-7)
        // 5. Move-assign and move-construct `expected` objects holding a
        //    copy-only type with deleted moves, in the value, error, and
        //    `void`-error positions, and check the move traits.  (C-8)
        //
        // Testing:
        //   expected& operator=(const expected&);
        //   expected& operator=(expected&&);
        //   template <class U> expected& operator=(U&&);
        //   template <class G> expected& operator=(const unexpected<G>&);
        //   template <class G> expected& operator=(unexpected<G>&&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY- AND MOVE-ASSIGNMENT OPERATORS"
                            "\n===================================\n");

        // C-1..3, C-5: copy and move assignment
        {
            if (verbose)
                printf("\tCopy and move assignment\n");

            // value -> value
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(20);
                e2 = e1;
                ASSERT(e2.has_value());
                ASSERTV(*e2, 10 == *e2);
            }

            // error -> error
            {
                bsl::expected<int, int> e1(bsl::unexpect, 10);
                bsl::expected<int, int> e2(bsl::unexpect, 20);
                e2 = e1;
                ASSERT(!e2.has_value());
                ASSERTV(e2.error(), 10 == e2.error());
            }

            // value -> error
            {
                bsl::expected<int, int> e1(bsl::unexpect, 10);
                bsl::expected<int, int> e2(20);
                e2 = e1;
                ASSERT(!e2.has_value());
                ASSERTV(e2.error(), 10 == e2.error());
            }

            // error -> value
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(bsl::unexpect, 20);
                e2 = e1;
                ASSERT(e2.has_value());
                ASSERTV(*e2, 10 == *e2);
            }

            // Move assignment value -> value.  `MovableTestType` (as opposed
            // to a short, small-object-optimized `bsl::string`) records the
            // move on both the source and the destination, so the test can
            // tell a move from a copy.
            typedef bsltf::MovableTestType MovableType;

            {
                bsl::expected<MovableType, int> e1(bsl::in_place, 10);
                bsl::expected<MovableType, int> e2(bsl::in_place, 20);
                e2 = MoveUtil::move(e1);
                ASSERT(e2.has_value());
                ASSERTV(e2.value().data(), 10 == e2.value().data());
                ASSERT(bsltf::MoveState::e_MOVED == e2.value().movedInto());
                ASSERT(bsltf::MoveState::e_MOVED == e1.value().movedFrom());
            }

            // Move assignment error -> error
            {
                bsl::expected<int, MovableType> e1(bsl::unexpect, 10);
                bsl::expected<int, MovableType> e2(bsl::unexpect, 20);
                e2 = MoveUtil::move(e1);
                ASSERT(!e2.has_value());
                ASSERTV(e2.error().data(), 10 == e2.error().data());
                ASSERT(bsltf::MoveState::e_MOVED == e2.error().movedInto());
                ASSERT(bsltf::MoveState::e_MOVED == e1.error().movedFrom());
            }

            // Move assignment error -> value (target transitions to value)
            {
                bsl::expected<MovableType, int> e1(bsl::in_place, 30);
                bsl::expected<MovableType, int> e2(bsl::unexpect, 99);
                e2 = MoveUtil::move(e1);
                ASSERT(e2.has_value());
                ASSERTV(e2.value().data(), 30 == e2.value().data());
            }

            // Move assignment value -> error (target transitions to error)
            {
                bsl::expected<int, MovableType> e1(bsl::unexpect, 40);
                bsl::expected<int, MovableType> e2(10);
                e2 = MoveUtil::move(e1);
                ASSERT(!e2.has_value());
                ASSERTV(e2.error().data(), 40 == e2.error().data());
            }
        }

        // C-6: self-assignment
        {
            if (verbose)
                printf("\tSelf-assignment\n");

            // Copy self-assignment, value state
            {
                bsl::expected<int, int>        e(10);
                const bsl::expected<int, int>& E = e;
                e = E;
                ASSERT(e.has_value());
                ASSERTV(*e, 10 == *e);
            }

            // Copy self-assignment, error state
            {
                bsl::expected<int, int>        e(bsl::unexpect, 10);
                const bsl::expected<int, int>& E = e;
                e = E;
                ASSERT(!e.has_value());
                ASSERTV(e.error(), 10 == e.error());
            }

            // Move self-assignment, value and error state.
            // `MovableAllocTestType` allocates, so a self-assignment that
            // naively frees and then reuses the same pointer (rather than
            // recognizing the source and target are the same object) would
            // be caught here, which a `bsl::string` short enough for the
            // small-object optimization could not catch.
            typedef bsltf::MovableAllocTestType AllocMovableType;

            {
                bsl::expected<AllocMovableType, int> e(bsl::in_place, 10);
                e = MoveUtil::move(e);
                ASSERT(e.has_value());
                ASSERTV(e.value().data(), 10 == e.value().data());
            }

            {
                bsl::expected<int, AllocMovableType> e(bsl::unexpect, 10);
                e = MoveUtil::move(e);
                ASSERT(!e.has_value());
                ASSERTV(e.error().data(), 10 == e.error().data());
            }
        }

        // C-4: assignment from a value
        {
            if (verbose)
                printf("\tAssignment from value\n");

            // Assign value when already in value state
            {
                bsl::expected<int, int> e(10);
                e = 42;
                ASSERT(e.has_value());
                ASSERTV(*e, 42 == *e);
            }

            // Assign value when in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                e = 42;
                ASSERT(e.has_value());
                ASSERTV(*e, 42 == *e);
            }

            // Assign string value
            {
                bsl::expected<bsl::string, int> e(bsl::unexpect, 1);
                e = bsl::string("hello");
                ASSERT(e.has_value());
                ASSERTV(e->c_str(), "hello" == *e);
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
            // Assign a braced list: `U` defaults to `T`, as in the standard.
            {
                typedef bsl::pair<int, int> Pair;

                bsl::expected<Pair, int> e(Pair(1, 2));
                e = {3, 4};
                ASSERT(e.has_value());
                ASSERTV(e->first, e->second, Pair(3, 4) == *e);

                bsl::expected<Pair, int> f(bsl::unexpect, 9);
                f = {5, 6};
                ASSERT(f.has_value());
                ASSERTV(f->first, f->second, Pair(5, 6) == *f);

                bsl::expected<Pair, bsl::string> g(bsl::unexpect, "error");
                g = {7, 8};
                ASSERT(g.has_value());
                ASSERTV(g->first, g->second, Pair(7, 8) == *g);
            }
#endif
        }

        // C-4: assignment from an `unexpected`
        {
            if (verbose)
                printf("\tAssignment from unexpected\n");

            // Assign const lvalue unexpected when in value state
            {
                bsl::expected<int, int> e(42);
                bsl::unexpected<int>    ue(99);
                e = ue;
                ASSERT(!e.has_value());
                ASSERTV(e.error(), 99 == e.error());
            }

            // Assign rvalue unexpected when in value state
            {
                bsl::expected<int, int> e(42);
                e = bsl::unexpected<int>(77);
                ASSERT(!e.has_value());
                ASSERTV(e.error(), 77 == e.error());
            }

            // Assign unexpected when already in error state
            {
                bsl::expected<int, int> e(bsl::unexpect, 10);
                bsl::unexpected<int>    ue(20);
                e = ue;
                ASSERT(!e.has_value());
                ASSERTV(e.error(), 20 == e.error());
            }

            // Assign rvalue unexpected when in error state
            {
                bsl::expected<int, bsl::string> e(bsl::unexpect, "old");
                e = bsl::unexpected<bsl::string>(
                                            bsl::in_place, "new");
                ASSERT(!e.has_value());
                ASSERTV(e.error().c_str(), "new" == e.error());
            }
        }

        // C-7: an `unexpected<G>` rvalue is moved from, not copied
        {
            if (verbose)
                printf("\tAssignment moves from an unexpected rvalue\n");

            typedef bsltf::MovableTestType MT;
            typedef bsltf::MoveState       MS;

            {
                bsl::expected<int, MT> e(1);
                bsl::unexpected<MT>    u(bsl::in_place, 2);
                e = MoveUtil::move(u);
                ASSERTV(e.error().data(), 2 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::expected<int, MT> e(bsl::unexpect, 3);
                bsl::unexpected<MT>    u(bsl::in_place, 4);
                e = MoveUtil::move(u);
                ASSERTV(e.error().data(), 4 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::expected<void, MT> e;
                bsl::unexpected<MT>     u(bsl::in_place, 5);
                e = MoveUtil::move(u);
                ASSERTV(e.error().data(), 5 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
            {
                bsl::expected<void, MT> e(bsl::unexpect, 6);
                bsl::unexpected<MT>     u(bsl::in_place, 7);
                e = MoveUtil::move(u);
                ASSERTV(e.error().data(), 7 == e.error().data());
                ASSERT(MS::e_MOVED == u.error().movedFrom());
            }
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        // C-8: an alternative whose moves are deleted but whose copies are
        // not.  Moving from an `expected` holding it copies instead, as with
        // the alternative itself.  Before C++20 the move operations are
        // unconditional, so this needs C++20; see {Pre-C++20 Differences}.
        if (verbose) printf("\tcopy fallback for deleted moves\n");
        {
            struct CopyOnly {
                int d_value;

                explicit CopyOnly(int value) : d_value(value) {}
                CopyOnly(const CopyOnly& original) noexcept
                : d_value(original.d_value) {}
                CopyOnly(CopyOnly&&) = delete;
                CopyOnly& operator=(const CopyOnly& rhs) noexcept
                {
                    d_value = rhs.d_value;
                    return *this;
                }
                CopyOnly& operator=(CopyOnly&&) = delete;
            };

            typedef bsl::expected<CopyOnly, int>  ValueObj;
            typedef bsl::expected<int, CopyOnly>  ErrorObj;
            typedef bsl::expected<void, CopyOnly> VoidObj;

            ASSERT(std::is_move_assignable<ValueObj>::value);
            ASSERT(std::is_move_assignable<ErrorObj>::value);
            ASSERT(std::is_move_assignable<VoidObj>::value);
            ASSERT(std::is_move_constructible<ValueObj>::value);
            ASSERT(std::is_move_constructible<ErrorObj>::value);
            ASSERT(std::is_move_constructible<VoidObj>::value);

            ValueObj mV(bsl::in_place, 1);
            ValueObj mV2(bsl::in_place, 2);
            mV = std::move(mV2);
            ASSERTV(mV->d_value, 2 == mV->d_value);
            ValueObj v3(std::move(mV));
            ASSERTV(v3->d_value, 2 == v3->d_value);

            ErrorObj mE(bsl::unexpect, 3);
            ErrorObj mE2(bsl::unexpect, 4);
            mE = std::move(mE2);
            ASSERTV(mE.error().d_value, 4 == mE.error().d_value);
            ErrorObj e3(std::move(mE));
            ASSERTV(e3.error().d_value, 4 == e3.error().d_value);

            VoidObj mW(bsl::unexpect, 5);
            VoidObj mW2(bsl::unexpect, 6);
            mW = std::move(mW2);
            ASSERTV(mW.error().d_value, 6 == mW.error().d_value);
            VoidObj w3(std::move(mW));
            ASSERTV(w3.error().d_value, 6 == w3.error().d_value);
        }
#endif
      } break;
      case 8: {
        // --------------------------------------------------------------------
        // SWAP MEMBER AND FREE FUNCTIONS
        //
        // Concerns:
        // 1. The member `swap` exchanges the states and contained alternatives
        //    of the two objects, in every combination of engaged alternative.
        // 2. The free `swap` does the same and is found by argument-dependent
        //    lookup.
        // 3. Swapping allocator-aware objects with equal allocators allocates
        //    nothing and leaves each allocator with its object.
        // 4. The `void` specialization swaps correctly.
        // 5. Swapping an object with itself leaves it unchanged.
        // 6. Allocator-aware objects swap even when an alternative is
        //    move-only.
        // 7. In C++20, `swap` is offered only under the standard's
        //    constraints: both types swappable and move constructible, and,
        //    unless the value type is `void`, at least one of them nothrow
        //    move constructible.
        // 8. If exchanging a value with an error throws, both objects keep
        //    their states and the error is restored, but whatever the
        //    throwing move did to its source remains.
        //
        // Plan:
        // 1. Swap objects in each of the four state combinations, with the
        //    member and then with the free function, and verify both operands
        //    each time.  (C-1..2)
        // 2. Repeat with allocator-aware alternatives under a
        //    `bslma::TestAllocatorMonitor`, and with a move-only
        //    allocator-aware value.  (C-3, C-6)
        // 3. Repeat with `bsl::expected<void, E>`.  (C-4)
        // 4. Swap an object with itself, with the member and then with the
        //    free function.  (C-5)
        // 5. In C++20, check `std::is_swappable` for types that meet and that
        //    miss the constraints.  (C-7)
        // 6. Swap a value with an error where the value's move throws, both
        //    before and after changing its source.  (C-8)
        //
        // Testing:
        //   void swap(expected&);
        //   void swap(expected&, expected&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nSWAP MEMBER AND FREE FUNCTIONS"
                            "\n==============================\n");

        // C-1..4: the member and free `swap`
        {
            if (verbose)
                printf("\tswap() member\n");

            // value <-> value
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(20);
                e1.swap(e2);
                ASSERTV(*e1, 20 == *e1);
                ASSERTV(*e2, 10 == *e2);
            }

            // error <-> error
            {
                bsl::expected<int, int> e1(bsl::unexpect, 10);
                bsl::expected<int, int> e2(bsl::unexpect, 20);
                e1.swap(e2);
                ASSERTV(e1.error(), 20 == e1.error());
                ASSERTV(e2.error(), 10 == e2.error());
            }

            // value <-> error
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(bsl::unexpect, 20);
                e1.swap(e2);
                ASSERT(!e1.has_value());
                ASSERTV(e1.error(), 20 == e1.error());
                ASSERT(e2.has_value());
                ASSERTV(*e2, 10 == *e2);
            }

            // error <-> value
            {
                bsl::expected<int, int> e1(bsl::unexpect, 10);
                bsl::expected<int, int> e2(20);
                e1.swap(e2);
                ASSERT(e1.has_value());
                ASSERTV(*e1, 20 == *e1);
                ASSERT(!e2.has_value());
                ASSERTV(e2.error(), 10 == e2.error());
            }

            // Free swap
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(20);
                using std::swap;
                swap(e1, e2);
                ASSERTV(*e1, 20 == *e1);
                ASSERTV(*e2, 10 == *e2);
            }

            // C-5: self-swap
            {
                bsl::expected<int, int> e(10);
                e.swap(e);
                ASSERTV(*e, 10 == *e);
            }

            {
                bsl::expected<int, int> e(bsl::unexpect, 10);
                using std::swap;
                swap(e, e);
                ASSERTV(e.error(), 10 == e.error());
            }
        }

        if (verbose)
            printf("\nTEST `swap`"
                   "\n===========\n");

        if (verbose) printf("\tnon-`void`, non-allocator-aware\n");
        {
            typedef bsl::expected<int, long> Obj;

            {   // value <-> value
                Obj a(1), b(2);
                a.swap(b);
                ASSERT(a.has_value() && b.has_value());
                ASSERTV(*a, 2 == *a);
                ASSERTV(*b, 1 == *b);
            }
            {   // error <-> error
                Obj a(bsl::unexpect, 1L), b(bsl::unexpect, 2L);
                a.swap(b);
                ASSERT(!a.has_value() && !b.has_value());
                ASSERTV(a.error(), 2L == a.error());
                ASSERTV(b.error(), 1L == b.error());
            }
            {   // value <-> error
                Obj a(1), b(bsl::unexpect, 2L);
                a.swap(b);
                ASSERT(!a.has_value() && b.has_value());
                ASSERTV(a.error(), 2L == a.error());
                ASSERTV(*b, 1 == *b);

                // and back again, via the free function
                swap(a, b);
                ASSERT(a.has_value() && !b.has_value());
                ASSERTV(*a, 1 == *a);
                ASSERTV(b.error(), 2L == b.error());
            }
        }

        if (verbose)
            printf("\tvalue <-> error, value type's move can throw\n");
        {
            // `int` is nothrow-move-constructible, so swapping a value into
            // `b`'s (error) storage must build it in a temporary first and
            // restore `b`'s error if that construction throws.
            typedef bsl::expected<ThrowingValue, int> Obj;

            const int k_LIVE = ThrowingValue::numLive();
            {
                Obj a(bsl::in_place, 1), b(bsl::unexpect, 2);
                a.swap(b);
                ASSERT(!a.has_value() && b.has_value());
                ASSERTV(a.error(), 2 == a.error());
                ASSERTV(b->value(), 1 == b->value());
            }
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE == ThrowingValue::numLive());

#ifdef BDE_BUILD_TARGET_EXC
            {
                Obj a(bsl::in_place, 3), b(bsl::unexpect, 4);

                ThrowingValue::throwAfter(0);  // next move throws

                bool caught = false;
                BSLS_TRY {
                    a.swap(b);
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 3 == ex.d_value);
                }
                ThrowingValue::neverThrow();

                ASSERT(caught);
                ASSERT(a.has_value() && !b.has_value());
                ASSERTV(a->value(), 3 == a->value());
                ASSERTV(b.error(), 4 == b.error());
            }
            {
                // A move that changes its source before throwing leaves that
                // change behind.  Both states and the error survive; the
                // value is whatever the failed move left in it.
                typedef bsl::expected<SpoilingValue, int> SpoilObj;

                SpoilObj a(bsl::in_place, 7), b(bsl::unexpect, 8);

                SpoilingValue::arm();

                bool caught = false;
                BSLS_TRY {
                    a.swap(b);
                    ASSERTV("exception not thrown", false);
                }
                BSLS_CATCH(const TestException& ex) {
                    caught = true;
                    ASSERTV(ex.d_value, 7 == ex.d_value);
                }

                ASSERT(caught);
                ASSERT(a.has_value() && !b.has_value());
                ASSERTV(a->value(), -1 == a->value());
                ASSERTV(b.error(), 8 == b.error());
            }
#endif  // BDE_BUILD_TARGET_EXC
            ASSERTV(ThrowingValue::numLive(),
                    k_LIVE == ThrowingValue::numLive());
        }

        if (verbose) printf("\tnon-`void`, allocator-aware\n");
        {
            typedef bsl::expected<bsl::string, bsl::string> Obj;

            bslma::TestAllocator ta("swap", veryVeryVeryVerbose);
            bslma::TestAllocator da("default", veryVeryVeryVerbose);

            bslma::DefaultAllocatorGuard dag(&da);

            const char *k_LONG_A = "a string long enough to force allocation";
            const char *k_LONG_B = "another string that also forces an alloc";

            Obj a(bsl::allocator_arg, &ta, bsl::in_place,    k_LONG_A);
            Obj b(bsl::allocator_arg, &ta, bsl::unexpect,    k_LONG_B);

            bslma::TestAllocatorMonitor dam(&da);

            a.swap(b);

            ASSERT(!a.has_value() && b.has_value());
            ASSERT(k_LONG_B == a.error());
            ASSERT(k_LONG_A == *b);
            ASSERTV(dam.isTotalSame());  // C-3: nothing from the default
        }

        if (verbose) printf("\tallocator-aware, move-only value\n");
        {
            typedef bsltf::MoveOnlyAllocTestType MoveOnly;
            typedef bsl::expected<MoveOnly, int> Obj;

            bslma::TestAllocator ta("swap-move-only", veryVeryVeryVerbose);

            Obj a(bsl::allocator_arg, &ta, bsl::in_place, 1);
            Obj b(bsl::allocator_arg, &ta, bsl::unexpect, 2);

            a.swap(b);
            ASSERT(!a.has_value() && b.has_value());
            ASSERTV(a.error(), 2 == a.error());
            ASSERTV(b->data(), 1 == b->data());

            swap(a, b);
            ASSERT(a.has_value() && !b.has_value());
            ASSERTV(a->data(), 1 == a->data());
            ASSERTV(b.error(), 2 == b.error());
        }

        if (verbose) printf("\t`void` specialization\n");
        {
            typedef bsl::expected<void, int> Obj;

            {   // value <-> value
                Obj a, b;
                a.swap(b);
                ASSERT(a.has_value() && b.has_value());
            }
            {   // error <-> error
                Obj a(bsl::unexpect, 1), b(bsl::unexpect, 2);
                a.swap(b);
                ASSERTV(a.error(), 2 == a.error());
                ASSERTV(b.error(), 1 == b.error());
            }
            {   // value <-> error, and back through the free function
                Obj a, b(bsl::unexpect, 3);
                a.swap(b);
                ASSERT(!a.has_value() && b.has_value());
                ASSERTV(a.error(), 3 == a.error());

                swap(a, b);
                ASSERT(a.has_value() && !b.has_value());
                ASSERTV(b.error(), 3 == b.error());
            }
        }

        if (verbose) printf("\t`void` specialization, allocator-aware\n");
        {
            typedef bsl::expected<void, bsl::string> Obj;

            bslma::TestAllocator ta("swap-void", veryVeryVeryVerbose);

            Obj a(bsl::allocator_arg, &ta);
            Obj b(bsl::allocator_arg,
                  &ta,
                  bsl::unexpect,
                  "a string long enough to force an allocation");

            a.swap(b);
            ASSERT(!a.has_value() && b.has_value());
            ASSERT("a string long enough to force an allocation" == a.error());
        }

        if (verbose) printf("\t`unexpected`\n");
        {
            bsl::unexpected<int> a(1), b(2);
            a.swap(b);
            ASSERTV(a.error(), 2 == a.error());
            ASSERTV(b.error(), 1 == b.error());

            swap(a, b);
            ASSERTV(a.error(), 1 == a.error());
            ASSERTV(b.error(), 2 == b.error());
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS) &&                        \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP17_BASELINE_LIBRARY)
        if (verbose) printf("\tconstraints\n");
        {
            // C-7: neither move is nothrow, so no swap of a value with an
            // error can be undone.
            ASSERT(!(std::is_swappable_v<
                              bsl::expected<ThrowingValue, ThrowingValue> >));
            ASSERT(!(std::is_swappable_v<bsl::expected<Immovable, int> >));
            ASSERT(!(std::is_swappable_v<bsl::expected<int, Immovable> >));
            ASSERT(!(std::is_swappable_v<bsl::expected<void, Immovable> >));

            ASSERT( (std::is_swappable_v<bsl::expected<ThrowingValue, int> >));
            ASSERT( (std::is_swappable_v<bsl::expected<int, ThrowingValue> >));
            ASSERT( (std::is_swappable_v<bsl::expected<int, int> >));
            ASSERT( (std::is_swappable_v<bsl::expected<bsl::string, int> >));
            ASSERT( (std::is_swappable_v<
                                   bsl::expected<void, ThrowingValue> >));
        }
#endif
      } break;
      case 7: {
        // --------------------------------------------------------------------
        // COPY AND MOVE CONSTRUCTORS
        //
        // Concerns:
        // 1. The copy constructor produces an object having the state and
        //    contained alternative of the original, and leaves the original
        //    unchanged.
        // 2. The move constructor does the same, moving rather than copying.
        // 3. Both work whichever alternative the source holds.
        // 4. Both are trivial when the corresponding operations of both
        //    alternatives are trivial and neither is allocator-aware.
        // 5. An alternative that is trivially movable but not copyable moves,
        //    trivially and without exception, in the value, error, and
        //    `void`-error positions, and is built from the original value.
        //
        // Plan:
        // 1. Copy- and move-construct from objects in the value and the error
        //    state and verify the result and the source.  (C-1..3)
        // 2. Check triviality with the `std::is_trivially_*` traits.  (C-4)
        // 3. Move `expected` objects holding `TrivialMoveOnly` and
        //    `GreedyTrivialMoveOnly` in each position; in C++20, check their
        //    move traits.  (C-5)
        //
        // Testing:
        //   expected(const expected&);
        //   expected(expected&&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY AND MOVE CONSTRUCTORS"
                            "\n==========================\n");

        // C-1..4: copy and move construction
        {
            if (verbose)
                printf("\tCopy and move construction\n");

            // Copy in value state
            bsl::expected<int, int> e1(42);
            bsl::expected<int, int> e2(e1);
            ASSERT(e2.has_value());
            ASSERTV(*e2, 42 == *e2);
            ASSERTV(*e1, 42 == *e1);

            // Copy in error state
            bsl::expected<int, int> e3(bsl::unexpect, 99);
            bsl::expected<int, int> e4(e3);
            ASSERT(!e4.has_value());
            ASSERTV(e4.error(), 99 == e4.error());

            // Move in value state.  `MovableTestType` (as opposed to a short,
            // small-object-optimized `bsl::string`) records the move on both
            // the source and the destination, so the test can tell a move
            // from a copy.
            typedef bsltf::MovableTestType MovableType;

            bsl::expected<MovableType, int> e5(bsl::in_place, 7);
            bsl::expected<MovableType, int> e6(MoveUtil::move(e5));
            ASSERT(e6.has_value());
            ASSERTV(e6.value().data(), 7 == e6.value().data());
            ASSERT(bsltf::MoveState::e_MOVED == e6.value().movedInto());
            ASSERT(bsltf::MoveState::e_MOVED == e5.value().movedFrom());

            // Move in error state
            bsl::expected<int, MovableType> e7(bsl::unexpect, 9);
            bsl::expected<int, MovableType> e8(MoveUtil::move(e7));
            ASSERT(!e8.has_value());
            ASSERTV(e8.error().data(), 9 == e8.error().data());
            ASSERT(bsltf::MoveState::e_MOVED == e8.error().movedInto());
            ASSERT(bsltf::MoveState::e_MOVED == e7.error().movedFrom());
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS) &&                        \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP20_BASELINE_LIBRARY) &&               \
    defined(BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES)
        // C-4: triviality, only possible where neither alternative is
        // allocator-aware; see {Pre-C++20 Differences}.
        if (verbose)
            printf("\ttriviality\n");
        {
            typedef bsl::expected<int, long> Trivial;
            ASSERT(std::is_trivially_copy_constructible<Trivial>::value);
            ASSERT(std::is_trivially_move_constructible<Trivial>::value);

            // A non-trivially-copyable alternative makes `expected`
            // non-trivially copyable in turn.
            typedef bsl::expected<bsl::string, int> NonTrivial;
            ASSERT(!std::is_trivially_copy_constructible<NonTrivial>::value);
            ASSERT(!std::is_trivially_move_constructible<NonTrivial>::value);

            // C-5: a trivially movable, move-only alternative leaves the move
            // trivial and `noexcept`, and copying unavailable.
            typedef bsl::expected<TrivialMoveOnly, int>  ValueObj;
            typedef bsl::expected<int, TrivialMoveOnly>  ErrorObj;
            typedef bsl::expected<void, TrivialMoveOnly> VoidObj;

            ASSERT(std::is_trivially_move_constructible<ValueObj>::value);
            ASSERT(std::is_trivially_move_constructible<ErrorObj>::value);
            ASSERT(std::is_trivially_move_constructible<VoidObj>::value);
            ASSERT(std::is_nothrow_move_constructible<ValueObj>::value);
            ASSERT(std::is_nothrow_move_constructible<ErrorObj>::value);
            ASSERT(std::is_nothrow_move_constructible<VoidObj>::value);
            ASSERT(!std::is_copy_constructible<ValueObj>::value);
            ASSERT(!std::is_copy_constructible<ErrorObj>::value);
            ASSERT(!std::is_copy_constructible<VoidObj>::value);
        }
#else
        if (verbose)
            printf("\ttriviality not available before C++20\n");
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
        // C-5: moving a trivially movable, move-only alternative, in each
        // position.  The greedy variant shows the alternative is built from
        // the original, not from the storage around it.
        if (verbose) printf("\ttrivially movable, move-only alternatives\n");
        {
            bsl::expected<TrivialMoveOnly, int> mV(bsl::in_place, 7);
            bsl::expected<TrivialMoveOnly, int> v(std::move(mV));
            ASSERTV(v->d_value, 7 == v->d_value);

            bsl::expected<int, TrivialMoveOnly> mE(bsl::unexpect, 8);
            bsl::expected<int, TrivialMoveOnly> e(std::move(mE));
            ASSERTV(e.error().d_value, 8 == e.error().d_value);

            bsl::expected<int, TrivialMoveOnly> mEV(5);
            bsl::expected<int, TrivialMoveOnly> ev(std::move(mEV));
            ASSERTV(*ev, 5 == *ev);

            bsl::expected<void, TrivialMoveOnly> mW(bsl::unexpect, 9);
            bsl::expected<void, TrivialMoveOnly> w(std::move(mW));
            ASSERTV(w.error().d_value, 9 == w.error().d_value);

            bsl::expected<GreedyTrivialMoveOnly, int> mGV(bsl::in_place, 7);
            bsl::expected<GreedyTrivialMoveOnly, int> gv(std::move(mGV));
            ASSERTV(gv->d_value, 7 == gv->d_value);

            bsl::expected<int, GreedyTrivialMoveOnly> mGE(bsl::unexpect, 8);
            bsl::expected<int, GreedyTrivialMoveOnly> ge(std::move(mGE));
            ASSERTV(ge.error().d_value, 8 == ge.error().d_value);

            bsl::expected<void, GreedyTrivialMoveOnly> mGW(bsl::unexpect, 9);
            bsl::expected<void, GreedyTrivialMoveOnly> gw(std::move(mGW));
            ASSERTV(gw.error().d_value, 9 == gw.error().d_value);
        }
#endif
      } break;
      case 6: {
        // --------------------------------------------------------------------
        // EQUALITY-COMPARISON OPERATORS
        //
        // Concerns:
        // 1. Two `expected` objects compare equal if and only if they hold the
        //    same alternative and the contained objects compare equal.
        // 2. An `expected` compares equal to a value when it holds that value,
        //    and to an `unexpected` when it holds that error.
        // 3. The comparisons are heterogeneous in both the value and the error
        //    type.
        // 4. `operator!=` is the negation of `operator==` in every case.
        // 5. The `void` specialization compares on state and error alone.
        // 6. Comparison allocates nothing.
        //
        // Plan:
        // 1. Compare objects in each combination of state and contained value
        //    with both operators.  (C-1, C-4)
        // 2. Compare against a bare value and against an `unexpected`.  (C-2)
        // 3. Compare `expected<int, int>` with `expected<long, long>`.  (C-3)
        // 4. Repeat on `bsl::expected<void, E>`.  (C-5)
        // 5. Compare allocator-aware objects under a
        //    `bslma::TestAllocatorMonitor`.  (C-6)
        //
        // Testing:
        //   bool operator==(const expected&, const expected<U, G>&);
        //   bool operator==(const expected&, const U&);
        //   bool operator==(const expected&, const unexpected<G>&);
        //   the corresponding `operator!=` overloads
        // --------------------------------------------------------------------

        if (verbose) printf("\nEQUALITY-COMPARISON OPERATORS"
                            "\n=============================\n");

        // C-1, C-4..6: `operator==` and `operator!=`
        {
            if (verbose)
                printf("\toperator==, operator!=\n");

            // operator== value == value
            {
                bsl::expected<int, int> e1(42);
                bsl::expected<int, int> e2(42);
                ASSERT(e1 == e2);
                ASSERT(!(e1 != e2));
            }

            // operator== error == error
            {
                bsl::expected<int, int> e1(bsl::unexpect, 42);
                bsl::expected<int, int> e2(bsl::unexpect, 42);
                ASSERT(e1 == e2);
                ASSERT(!(e1 != e2));
            }

            // operator!= value != error
            {
                bsl::expected<int, int> e1(42);
                bsl::expected<int, int> e2(bsl::unexpect, 42);
                ASSERT(!(e1 == e2));
                ASSERT(e1 != e2);
            }

            // operator!= different values
            {
                bsl::expected<int, int> e1(10);
                bsl::expected<int, int> e2(20);
                ASSERT(!(e1 == e2));
                ASSERT(e1 != e2);
            }

            // operator!= different errors
            {
                bsl::expected<int, int> e1(bsl::unexpect, 10);
                bsl::expected<int, int> e2(bsl::unexpect, 20);
                ASSERT(!(e1 == e2));
                ASSERT(e1 != e2);
            }
        }

        // C-2..3: comparison with a value and with an `unexpected`
        {
            if (verbose)
                printf("\tComparison with value and unexpected\n");

            // expected == value
            {
                bsl::expected<int, int> e(42);
                ASSERT(e == 42);
                ASSERT(42 == e);
                ASSERT(!(e == 99));
                ASSERT(!(99 == e));
                ASSERT(e != 99);
                ASSERT(99 != e);
                ASSERT(!(e != 42));
                ASSERT(!(42 != e));
            }

            // expected in error state != value
            {
                bsl::expected<int, int> e(bsl::unexpect, 42);
                ASSERT(!(e == 42));
                ASSERT(!(42 == e));
                ASSERT(e != 42);
                ASSERT(42 != e);
            }

            // expected == unexpected
            {
                bsl::expected<int, int> e(bsl::unexpect, 42);
                bsl::unexpected<int>    ue(42);
                ASSERT(e == ue);
                ASSERT(ue == e);
                ASSERT(!(e != ue));
                ASSERT(!(ue != e));
            }

            // expected in value state != unexpected
            {
                bsl::expected<int, int> e(10);
                bsl::unexpected<int>    ue(10);
                ASSERT(!(e == ue));
                ASSERT(!(ue == e));
                ASSERT(e != ue);
                ASSERT(ue != e);
            }

            // expected in error state != unexpected with different error
            {
                bsl::expected<int, int> e(bsl::unexpect, 42);
                bsl::unexpected<int>    ue(99);
                ASSERT(!(e == ue));
                ASSERT(!(ue == e));
                ASSERT(e != ue);
                ASSERT(ue != e);
            }
        }


        if (verbose)
            printf("\nTEST COMPARISON OPERATORS"
                   "\n=========================\n");

        if (verbose) printf("\t`expected` vs `expected`\n");
        {
            typedef bsl::expected<int, long> Obj;

            const Obj v1(1), v1b(1), v2(2);
            const Obj e1(bsl::unexpect, 1L), e1b(bsl::unexpect, 1L);
            const Obj e2(bsl::unexpect, 2L);

            ASSERT(  v1 == v1b );  ASSERT(!(v1 != v1b));
            ASSERT(!(v1 == v2 ));  ASSERT(  v1 != v2  );
            ASSERT(  e1 == e1b );  ASSERT(!(e1 != e1b));
            ASSERT(!(e1 == e2 ));  ASSERT(  e1 != e2  );

            // C-1: same contained bit pattern, different state, still unequal
            ASSERT(!(v1 == e1));   ASSERT(v1 != e1);
            ASSERT(!(e1 == v1));   ASSERT(e1 != v1);
        }

        if (verbose) printf("\theterogeneous `expected` comparison\n");
        {
            const bsl::expected<int,   long> a(1);
            const bsl::expected<short, int>  b(static_cast<short>(1));
            const bsl::expected<short, int>  c(static_cast<short>(2));

            ASSERT(  a == b );  ASSERT(!(a != b));
            ASSERT(!(a == c));  ASSERT(  a != c );

            const bsl::expected<int,   long> d(bsl::unexpect, 5L);
            const bsl::expected<short, int>  e(bsl::unexpect, 5);
            const bsl::expected<short, int>  f(bsl::unexpect, 6);

            ASSERT(  d == e );  ASSERT(!(d != e));
            ASSERT(!(d == f));  ASSERT(  d != f );
        }

        if (verbose) printf("\t`expected` vs value\n");
        {
            const bsl::expected<int, long> v(1);
            const bsl::expected<int, long> e(bsl::unexpect, 1L);

            ASSERT(  v == 1 );  ASSERT(  1 == v );
            ASSERT(!(v != 1));  ASSERT(!(1 != v));
            ASSERT(!(v == 2));  ASSERT(!(2 == v));
            ASSERT(  v != 2 );  ASSERT(  2 != v );

            // in the error state, never equal to a value
            ASSERT(!(e == 1));  ASSERT(!(1 == e));
            ASSERT(  e != 1 );  ASSERT(  1 != e );
        }

        if (verbose) printf("\t`expected` vs `unexpected`\n");
        {
            const bsl::expected<int, long>  v(1);
            const bsl::expected<int, long>  e(bsl::unexpect, 1L);
            const bsl::unexpected<long>     u1(1L);
            const bsl::unexpected<long>     u2(2L);

            ASSERT(  e == u1 );  ASSERT(  u1 == e );
            ASSERT(!(e != u1));  ASSERT(!(u1 != e));
            ASSERT(!(e == u2));  ASSERT(  e != u2 );

            // in the value state, never equal to an `unexpected`
            ASSERT(!(v == u1));  ASSERT(!(u1 == v));
            ASSERT(  v != u1 );  ASSERT(  u1 != v );
        }

        if (verbose) printf("\t`void` specialization\n");
        {
            typedef bsl::expected<void, int> Obj;

            const Obj v, v2;
            const Obj e1(bsl::unexpect, 1), e1b(bsl::unexpect, 1);
            const Obj e2(bsl::unexpect, 2);

            ASSERT(  v == v2 );  ASSERT(!(v != v2));
            ASSERT(  e1 == e1b); ASSERT(!(e1 != e1b));
            ASSERT(!(e1 == e2)); ASSERT(  e1 != e2 );
            ASSERT(!(v == e1 )); ASSERT(  v != e1  );

            const bsl::unexpected<int> u1(1);
            ASSERT(  e1 == u1 ); ASSERT(  u1 == e1 );
            ASSERT(!(v  == u1)); ASSERT(  v  != u1 );
        }

        if (verbose) printf("\tallocator-aware types\n");
        {
            typedef bsl::expected<bsl::string, bsl::string> Obj;

            const Obj a(bsl::in_place, "value");
            const Obj b(bsl::in_place, "value");
            const Obj c(bsl::unexpect, "value");

            bslma::TestAllocatorMonitor dam(&defaultAllocator);

            ASSERT(  a == b );  ASSERT(!(a != b));
            ASSERT(!(a == c));  ASSERT(  a != c );
            ASSERT(  a == bsl::string("value"));
            ASSERT(  c == bsl::unexpected<bsl::string>("value"));

            ASSERT(dam.isTotalSame());  // C-6: comparison allocates nothing
        }
      } break;
      case 5: {
        // --------------------------------------------------------------------
        // PRINT AND OUTPUT OPERATOR: not applicable
        //
        // Concerns:
        // 1. `bsl::expected` is a standard type; neither the standard nor this
        //    implementation gives it a `print` method or an `operator<<`.
        //
        // Plan:
        // 1. There is nothing to test.  (C-1)
        //
        // Testing:
        //   PRINT AND OUTPUT OPERATOR: not applicable
        // --------------------------------------------------------------------

        if (verbose) printf("\nPRINT AND OUTPUT OPERATOR: not applicable"
                            "\n=========================================\n");
      } break;
      case 4: {
        // --------------------------------------------------------------------
        // BASIC ACCESSORS
        //
        // Concerns:
        // 1. `has_value` and `operator bool` report which alternative is
        //    engaged.
        // 2. `operator*` and `operator->` return the contained value, with the
        //    reference type matching the value category and constness of the
        //    object.
        // 3. `value()` returns the contained value with the same
        //    ref-qualification; case 15 covers what it does in the error
        //    state.
        // 4. `error()` returns the contained error with the same
        //    ref-qualification.
        // 5. `value_or` and `error_or` return the contained alternative when
        //    it is engaged and the supplied default otherwise.
        // 6. `get_allocator` returns the allocator in use.
        // 7. The accessors do not allocate.
        //
        // Plan:
        // 1. Create objects in both states and call each accessor, verifying
        //    both the value and, with `bsl::is_same` on `decltype`, the
        //    return type.  (C-1..4)
        // 2. Call `value_or` and `error_or` on objects in both states.  (C-5)
        // 3. Call `get_allocator` on an allocator-aware object built on a test
        //    allocator.  (C-6)
        // 4. Wrap the case in a `bslma::TestAllocatorMonitor` on the default
        //    allocator.  (C-7)
        //
        // Testing:
        //   explicit operator bool() const;
        //   bool has_value() const;
        //   const T *operator->() const;
        //   T       *operator->();
        //   const T&  operator*() const&;
        //   T&        operator*() &;
        //   const T&& operator*() const&&;
        //   T&&       operator*() &&;
        //   T&  value() &;  (and the three other ref-qualified overloads)
        //   E&  error() &;  (and the three other ref-qualified overloads)
        //   T value_or(U&&) const&;   T value_or(U&&) &&;
        //   E error_or(G&&) const&;   E error_or(G&&) &&;
        // --------------------------------------------------------------------

        if (verbose) printf("\nBASIC ACCESSORS"
                            "\n===============\n");

        // C-1: `has_value()` and `operator bool`
        {
            if (verbose)
                printf("\thas_value() and operator bool\n");

            bsl::expected<int, int> val(42);
            ASSERT(val.has_value());
            ASSERT(static_cast<bool>(val));

            bsl::expected<int, int> err(bsl::unexpect, 99);
            ASSERT(!err.has_value());
            ASSERT(!static_cast<bool>(err));
        }

        // C-2: `operator*` and `operator->`
        {
            if (verbose)
                printf("\toperator* and operator->\n");

            // operator->
            bsl::expected<bsl::string, int> e1(bsl::in_place, "hello");
            ASSERTV(e1->size(), 5u == e1->size());

            // Non-const: operator* &
            {
                bsl::expected<int, int> e(42);
                int&                    ref = *e;
                ASSERT(42 == ref);
                ref = 99;
                ASSERT(99 == *e);
            }

            // Const: operator* const&
            {
                const bsl::expected<int, int> e(42);
                const int&                    ref = *e;
                ASSERT(42 == ref);
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Rvalue: operator* &&
            {
                bsl::expected<bsl::string, int> e(bsl::in_place, "rv");
                bsl::string                     s = *MoveUtil::move(e);
                ASSERTV(s.c_str(), "rv" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Const rvalue: operator* const&&
            {
                const bsl::expected<int, int> e(42);
                const int&&                   ref = *MoveUtil::move(e);
                ASSERT(42 == ref);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }

        // C-3: `value()`
        {
            if (verbose)
                printf("\tvalue()\n");

            // Returns value when has_value()
            {
                bsl::expected<int, bsl::string> e(42);
                ASSERTV(e.value(), 42 == e.value());
            }

            // Throws when !has_value() - already tested in case 15, but
            // verify basic behavior here too
#ifdef BDE_BUILD_TARGET_EXC
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                bool threw = false;
                BSLS_TRY {
                    (void)e.value();
                }
                BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
                    threw = true;
                    ASSERT(99 == ex.error());
                }
                ASSERT(threw);
            }
#endif  // BDE_BUILD_TARGET_EXC

            // const& overload
            {
                const bsl::expected<int, int> e(42);
                const int&                    ref = e.value();
                ASSERT(42 == ref);
            }

            // const& overload, throws when !has_value()
#ifdef BDE_BUILD_TARGET_EXC
            {
                const bsl::expected<int, int> e(bsl::unexpect, 17);
                bool threw = false;
                BSLS_TRY {
                    (void)e.value();
                }
                BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
                    threw = true;
                    ASSERT(17 == ex.error());
                }
                ASSERT(threw);
            }
#endif  // BDE_BUILD_TARGET_EXC

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // && overload
            {
                bsl::expected<bsl::string, int> e(bsl::in_place, "move");
                bsl::string s = MoveUtil::move(e).value();
                ASSERTV(s.c_str(), "move" == s);
            }

            // && overload, non-allocator-aware
            {
                bsl::expected<int, int> e(24);
                int                     v = MoveUtil::move(e).value();
                ASSERT(24 == v);
            }

            // && overload, throws when !has_value(), allocator-aware
#ifdef BDE_BUILD_TARGET_EXC
            {
                bsl::expected<bsl::string, int> e(bsl::unexpect, 31);
                bool                            threw = false;
                BSLS_TRY {
                    (void)MoveUtil::move(e).value();
                }
                BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
                    threw = true;
                    ASSERT(31 == ex.error());
                }
                ASSERT(threw);
            }
#endif  // BDE_BUILD_TARGET_EXC
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // const&& overload
            {
                const bsl::expected<int, int> e(42);
                const int&& ref = MoveUtil::move(e).value();
                ASSERT(42 == ref);
            }

            // const&& overload, throws when !has_value()
#ifdef BDE_BUILD_TARGET_EXC
            {
                const bsl::expected<int, int> e(bsl::unexpect, 23);
                bool threw = false;
                BSLS_TRY {
                    (void)MoveUtil::move(e).value();
                }
                BSLS_CATCH(const bsl::bad_expected_access<int>& ex) {
                    threw = true;
                    ASSERT(23 == ex.error());
                }
                ASSERT(threw);
            }
#endif  // BDE_BUILD_TARGET_EXC
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }

        // C-4: `error()` ref-qualifications
        {
            if (verbose)
                printf("\terror() ref-qualifications\n");

            // & overload
            {
                bsl::expected<int, int> e(bsl::unexpect, 42);
                int&                    ref = e.error();
                ASSERT(42 == ref);
                ref = 99;
                ASSERT(99 == e.error());
            }

            // const& overload
            {
                const bsl::expected<int, int> e(bsl::unexpect, 42);
                const int&                    ref = e.error();
                ASSERT(42 == ref);
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // && overload
            {
                bsl::expected<int, bsl::string> e(bsl::unexpect, "err");
                bsl::string s = MoveUtil::move(e).error();
                ASSERTV(s.c_str(), "err" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // const&& overload
            {
                const bsl::expected<int, int> e(bsl::unexpect, 42);
                const int&& ref = MoveUtil::move(e).error();
                ASSERT(42 == ref);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }

        // C-6: `get_allocator()`
        {
            if (verbose)
                printf("\tget_allocator()\n");

            bslma::TestAllocator ta("alloc", veryVeryVeryVerbose);
            bsl::expected<bsl::string, bsl::string> e(bsl::allocator_arg,
                                                      &ta,
                                                      "test");
            ASSERTV((void *)e.get_allocator().mechanism(),
                    &ta == e.get_allocator().mechanism());
        }

        // C-5: `value_or()`
        {
            if (verbose)
                printf("\tvalue_or()\n");

            // Returns value when engaged (const& overload)
            {
                const bsl::expected<int, int> e(42);
                ASSERTV(e.value_or(99), 42 == e.value_or(99));
            }

            // Returns default when in error state (const& overload)
            {
                const bsl::expected<int, int> e(bsl::unexpect, 1);
                ASSERTV(e.value_or(99), 99 == e.value_or(99));
            }

            // Returns value when engaged, allocator-aware (const& overload)
            {
                const bsl::expected<bsl::string, int> e(bsl::in_place, "val");
                bsl::string s = e.value_or("def");
                ASSERTV(s.c_str(), "val" == s);
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Returns value when engaged (&& overload)
            {
                bsl::expected<bsl::string, int> e(bsl::in_place, "val");
                bsl::string s = MoveUtil::move(e).value_or("def");
                ASSERTV(s.c_str(), "val" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Returns default when in error state (&& overload)
            {
                bsl::expected<bsl::string, int> e(bsl::unexpect, 1);
                bsl::string s = MoveUtil::move(e).value_or("def");
                ASSERTV(s.c_str(), "def" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }

        // C-5: `error_or()`
        {
            if (verbose)
                printf("\terror_or()\n");

            // Returns error when in error state (const& overload)
            {
                const bsl::expected<int, int> e(bsl::unexpect, 42);
                ASSERTV(e.error_or(99), 42 == e.error_or(99));
            }

            // Returns default when engaged (const& overload)
            {
                const bsl::expected<int, int> e(10);
                ASSERTV(e.error_or(99), 99 == e.error_or(99));
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Returns error when in error state (&& overload)
            {
                bsl::expected<int, bsl::string> e(bsl::unexpect, "err");
                bsl::string s = MoveUtil::move(e).error_or("def");
                ASSERTV(s.c_str(), "err" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            // Returns default when engaged (&& overload)
            {
                bsl::expected<int, bsl::string> e(42);
                bsl::string s = MoveUtil::move(e).error_or("def");
                ASSERTV(s.c_str(), "def" == s);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        }
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // TEST APPARATUS
        //
        // Concerns:
        // 1. The lifecycle-tracking types used throughout this driver count
        //    constructions, copies, moves, assignments, and destructions
        //    accurately.
        // 2. The allocator-aware variants report the allocator they were
        //    given, and release what they allocated.
        //
        // Plan:
        // 1. Run `testLifecycleTracker` over each tracker type, which creates,
        //    copies, moves, assigns, and destroys objects in a known sequence
        //    and verifies the counters after each step.  (C-1..2)
        //
        // Testing:
        //   TEST APPARATUS
        // --------------------------------------------------------------------

        if (verbose) printf("\nTEST APPARATUS"
                            "\n==============\n");


        if (verbose)
            printf("\nLIFECYCLE TRACKER TEST\n"
                   "======================\n");

        testLifecycleTracker<LifecycleTracker>(verbose,
                                               veryVerbose,
                                               "LifecycleTracker");

        testLifecycleTracker<BslmaLifecycleTracker>(verbose,
                                                    veryVerbose,
                                                    "BslmaLifecycleTracker");

        testLifecycleTracker<BslAllocatorLifecycleTracker>(
                                               verbose,
                                               veryVerbose,
                                               "BslAllocatorLifecycleTracker");

        testLifecycleTracker<ArgTLifecycleTracker>(verbose,
                                                   veryVerbose,
                                                   "ArgTLifecycleTracker");
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // PRIMARY MANIPULATORS
        //
        // Concerns:
        // 1. `expected<T, E>` default-constructs in the value state with a
        //    value-initialized `T`.
        // 2. It can be constructed from a value of type `T`, from an
        //    `unexpected<G>`, in place with `bsl::in_place`, and in the error
        //    state with `bsl::unexpect`.
        // 3. The `in_place_t` and `unexpect_t` constructors also accept an
        //    initializer list.
        // 4. `emplace` replaces the contained value, transitioning out of the
        //    error state when necessary, and returns a reference to it.
        // 5. The destructor destroys whichever alternative is engaged.
        //
        // Plan:
        // 1. Default-construct an `expected<int, int>` and verify it holds 0.
        //    (C-1)
        // 2. Construct from an `int` lvalue and rvalue, from an
        //    `unexpected<int>` lvalue and rvalue, with `bsl::in_place`, and
        //    with `bsl::unexpect`, with and without an initializer list.
        //    (C-2..3)
        // 3. Call `emplace` on objects in both states and verify the result.
        //    (C-4)
        // 4. Let objects holding lifecycle-tracking alternatives go out of
        //    scope and verify the destruction counts.  (C-5)
        //
        // Testing:
        //   expected();
        //   template <class U> expected(U&&);
        //   template <class G> expected(const unexpected<G>&);
        //   template <class G> expected(unexpected<G>&&);
        //   template <class... A> explicit expected(in_place_t, A&&...);
        //   template <class... A> explicit expected(unexpect_t, A&&...);
        //   explicit expected(in_place_t, il<L>, A&&...);
        //   explicit expected(unexpect_t, il<L>, A&&...);
        //   ~expected();
        //   template <class... A> T& emplace(A&&...);
        //   template <class L, class... A> T& emplace(il<L>, A&&...);
        // --------------------------------------------------------------------

        if (verbose) printf("\nPRIMARY MANIPULATORS"
                            "\n====================\n");

        // C-1: default construction
        {
            if (verbose)
                printf("\tDefault construction\n");

            bsl::expected<int, int> e;
            ASSERT(e.has_value());
            ASSERT(*e == 0);

            bsl::expected<bsl::string, int> es;
            ASSERT(es.has_value());
            ASSERT(*es == "");
        }

        // C-2: value construction
        {
            if (verbose)
                printf("\tValue construction\n");

            // From lvalue
            const int val = 42;
            bsl::expected<int, int> e1(val);
            ASSERT(e1.has_value());
            ASSERTV(*e1, 42 == *e1);

            // From rvalue
            bsl::expected<int, int> e2(99);
            ASSERT(e2.has_value());
            ASSERTV(*e2, 99 == *e2);

            // Implicit conversion
            bsl::expected<long, int> e3 = 123;
            ASSERT(e3.has_value());
            ASSERTV(*e3, 123L == *e3);
        }

        // C-2: construction from an `unexpected`
        {
            if (verbose)
                printf("\tConstruction from unexpected\n");

            // From lvalue unexpected
            bsl::unexpected<int> ue(42);
            bsl::expected<bsl::string, int> e1(ue);
            ASSERT(!e1.has_value());
            ASSERTV(e1.error(), 42 == e1.error());

            // From rvalue unexpected
            bsl::expected<bsl::string, int> e2(bsl::unexpected<int>(99));
            ASSERT(!e2.has_value());
            ASSERTV(e2.error(), 99 == e2.error());

            // Converting unexpected
            bsl::unexpected<int> ue2(10);
            bsl::expected<bsl::string, long> e3(ue2);
            ASSERT(!e3.has_value());
            ASSERTV(e3.error(), 10L == e3.error());
        }

        // C-2..3: in-place value construction
        {
            if (verbose)
                printf("\tIn-place value construction\n");

            bsl::expected<bsl::string, int> e1(bsl::in_place, 5, 'x');
            ASSERT(e1.has_value());
            ASSERTV(e1.value().c_str(), "xxxxx" == e1.value());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
            bsl::expected<bsl::vector<int>, int> e2(bsl::in_place,
                                                    {1, 2, 3});
            ASSERT(e2.has_value());
            ASSERTV(e2.value().size(), 3u == e2.value().size());
            ASSERT(1 == e2.value()[0]);
            ASSERT(2 == e2.value()[1]);
            ASSERT(3 == e2.value()[2]);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        }

        // C-2..3: in-place error construction (`unexpect`)
        {
            if (verbose)
                printf("\tIn-place error construction (unexpect)\n");

            bsl::expected<int, bsl::string> e1(bsl::unexpect, 5, 'e');
            ASSERT(!e1.has_value());
            ASSERTV(e1.error().c_str(), "eeeee" == e1.error());

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
            bsl::expected<int, bsl::vector<int> > e2(bsl::unexpect,
                                                     {4, 5, 6});
            ASSERT(!e2.has_value());
            ASSERTV(e2.error().size(), 3u == e2.error().size());
            ASSERT(4 == e2.error()[0]);
            ASSERT(5 == e2.error()[1]);
            ASSERT(6 == e2.error()[2]);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        }

        // C-4: `emplace()`
        {
            if (verbose)
                printf("\templace()\n");

            // emplace with arguments, replacing existing value
            {
                bsl::expected<int, int> e(10);
                int& ref = e.emplace(42);
                ASSERT(e.has_value());
                ASSERTV(*e, 42 == *e);
                ASSERT(&ref == &*e);
            }

            // emplace transitioning from error to value state
            {
                bsl::expected<int, int> e(bsl::unexpect, 99);
                int& ref = e.emplace(42);
                ASSERT(e.has_value());
                ASSERTV(*e, 42 == *e);
                ASSERT(&ref == &*e);
            }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
            // emplace with an initializer list.  `emplace` requires nothrow
            // construction, which `bsl::vector` cannot offer, hence the
            // dedicated `NothrowInitListType`.
            {
                bsl::expected<NothrowInitListType, int> e(bsl::unexpect, 99);
                NothrowInitListType& ref = e.emplace({1, 2, 3});
                ASSERT(e.has_value());
                ASSERTV(e.value().size(), 3 == e.value().size());
                ASSERT(1 == e.value().first());
                ASSERT(&ref == &*e);
            }
#endif  // BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        }

        // C-5: the destructor destroys whichever alternative is engaged.
        {
            if (verbose)
                printf("\tdestructor\n");

            typedef bsl::expected<LifecycleTracker, int> ValueObj;
            typedef bsl::expected<int, LifecycleTracker> ErrorObj;

            LifecycleTracker::resetCounters();
            {
                ValueObj e(bsl::in_place, LifecycleTracker(1));
                LifecycleTracker::resetCounters();
            }
            ASSERTV(LifecycleTracker::numDestructions(),
                    1 == LifecycleTracker::numDestructions());

            LifecycleTracker::resetCounters();
            {
                ErrorObj e(bsl::unexpect, LifecycleTracker(2));
                LifecycleTracker::resetCounters();
            }
            ASSERTV(LifecycleTracker::numDestructions(),
                    1 == LifecycleTracker::numDestructions());
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
        if (verbose) printf("\tin-place constructor constraints\n");
        {
            // In C++20 the `in_place` and `unexpect` constructors are offered
            // only if the alternative is constructible from the arguments,
            // and, for a `void` value type, `in_place` takes no arguments.
            typedef bsl::expected<int, int>                 Obj;
            typedef bsl::expected<void, int>                VObj;
            typedef bsl::expected<bsl::string, bsl::string> AObj;
            typedef bsl::allocator<>                        Alloc;

            ASSERT(!(std::is_constructible<Obj,
                                           bsl::in_place_t,
                                           const char *>::value));
            ASSERT(!(std::is_constructible<Obj,
                                           bsl::unexpect_t,
                                           const char *>::value));
            ASSERT(!(std::is_constructible<VObj,
                                           bsl::in_place_t,
                                           int>::value));
            ASSERT(!(std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           Alloc,
                                           bsl::in_place_t,
                                           int *>::value));
            ASSERT(!(std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           Alloc,
                                           bsl::unexpect_t,
                                           int *>::value));
            ASSERT(!(std::is_constructible<Obj,
                                           bsl::in_place_t,
                                    std::initializer_list<int>&>::value));
            ASSERT(!(std::is_constructible<Obj,
                                           bsl::unexpect_t,
                                    std::initializer_list<int>&>::value));

            ASSERT( (std::is_constructible<Obj, bsl::in_place_t, int>::value));
            ASSERT( (std::is_constructible<Obj,
                                           bsl::unexpect_t,
                                           long>::value));
            ASSERT( (std::is_constructible<VObj, bsl::in_place_t>::value));
            ASSERT( (std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           Alloc,
                                           bsl::in_place_t,
                                           const char *>::value));
            ASSERT( (std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           Alloc,
                                           bsl::unexpect_t,
                                           const char *>::value));
            ASSERT( (std::is_constructible<
                                        bsl::expected<bsl::vector<int>, int>,
                                        bsl::in_place_t,
                                        std::initializer_list<int>&>::value));
        }
#endif
      } break;
      case 1: {
        // --------------------------------------------------------------------
        // BREATHING TEST
        //
        // Concerns:
        // 1. The class is sufficiently functional to enable comprehensive
        //    testing in subsequent test cases.
        //
        // Plan:
        // 1. Create an `expected` in each state, read the contained
        //    alternative back, assign, swap, and compare.  (C-1)
        //
        // Testing:
        //   BREATHING TEST
        // --------------------------------------------------------------------

        if (verbose) printf("\nBREATHING TEST"
                            "\n==============\n");

        bsl::expected<int, bsl::string> mX(3);
        ASSERT(mX.has_value());
        ASSERTV(*mX, 3 == *mX);

        bsl::expected<int, bsl::string> mY(bsl::unexpect, "oops");
        ASSERT(!mY.has_value());
        ASSERTV(mY.error().c_str(), "oops" == mY.error());

        const bsl::expected<int, bsl::string> Z(mX);
        ASSERT(Z.has_value());
        ASSERT(Z == mX);
        ASSERT(Z != mY);

        mX.swap(mY);
        ASSERT(!mX.has_value());
        ASSERT(mY.has_value());

        mX = 7;
        ASSERTV(*mX, 7 == *mX);
        ASSERTV(mX.value(), 7 == mX.value());

        mX = bsl::unexpected<bsl::string>("again");
        ASSERT(!mX.has_value());
        ASSERTV(mX.value_or(0), 0 == mX.value_or(0));

        bsl::expected<void, int> mV;
        ASSERT(mV.has_value());
        mV.value();
      } break;
      default: {
        fprintf(stderr, "WARNING: CASE `%d' NOT FOUND.\n", test);
        testStatus = -1;
      }
    }

    // CONCERN: no memory is leaked through either the default or the global
    // allocator.
    ASSERTV(defaultAllocator.numBlocksInUse(),
            0 == defaultAllocator.numBlocksInUse());
    ASSERTV(globalAllocator.numBlocksInUse(),
            0 == globalAllocator.numBlocksInUse());

    if (testStatus > 0) {
        fprintf(stderr, "Error, non-zero test status = %d.\n", testStatus);
    }

    return testStatus;
}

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
