// bslstl_unexpected.t.cpp                                            -*-C++-*-
#include <bslstl_unexpected.h>

#include <bslma_allocator.h>
#include <bslma_default.h>
#include <bslma_defaultallocatorguard.h>
#include <bslma_destructionutil.h>
#include <bslma_destructorguard.h>
#include <bslma_testallocator.h>
#include <bslma_testallocatormonitor.h>
#include <bslma_usesbslmaallocator.h>

#include <bslmf_assert.h>
#include <bslmf_integralconstant.h>
#include <bslmf_isconvertible.h>
#include <bslmf_issame.h>
#include <bslmf_movableref.h>
#include <bslmf_nestedtraitdeclaration.h>
#include <bslmf_usesallocator.h>
#include <bslmf_usesallocatorargt.h>

#include <bsls_assert.h>
#include <bsls_bsltestutil.h>
#include <bsls_compilerfeatures.h>
#include <bsls_libraryfeatures.h>
#include <bsls_nameof.h>
#include <bsls_objectbuffer.h>
#include <bsls_review.h>
#include <bsls_types.h>

// `bslstl_ostream.h` once put the C++98 function `std::unexpected` into
// namespace `bsl`, which clashed with the class template before C++17.
#include <bslstl_ostream.h>  // for testing only
#include <bslstl_string.h>  // for testing only
#include <bslstl_vector.h>  // for testing only

#include <bsltf_allocargumenttype.h>
#include <bsltf_allocemplacabletesttype.h>
#include <bsltf_argumenttype.h>
#include <bsltf_convertiblevaluewrapper.h>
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

#include <new>       // placement `new`

#include <errno.h>   // `EDOM`
#include <stdio.h>   // `printf`, `fflush`, `fprintf`
#include <stdlib.h>  // `atoi`
#include <string.h>  // `strcmp`

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#include <utility>  // `std::move`
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
#include <type_traits>
#endif

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP20_CONCEPTS
#include <concepts>  // `std::equality_comparable`
#endif

// ============================================================================
//                                 TEST PLAN
// ----------------------------------------------------------------------------
//                                  Overview
//                                  --------
// The component under test provides the allocator-aware class template
// `bsl::unexpected<t_ERROR_TYPE>`, which wraps a single error value, and the
// empty tag type `bsl::unexpect_t` together with its `bsl::unexpect` object.
//
// `bsl::unexpected` is a value-semantic type with exactly one salient
// attribute: the contained error.  There is no default constructor and no
// "empty" state, so the primary manipulator is the value constructor -- the
// constrained `explicit unexpected(t_OTHER_ERROR_TYPE&&)` -- and the basic
// accessor is the ref-qualified `error` family.  The component provides no
// `print` method, no `operator<<`, and no `bslx` support, so those canonical
// cases are "not applicable" below and say so explicitly rather than being
// omitted.
//
// The type is allocator-aware if -- and only if -- `t_ERROR_TYPE` is, in
// which case every constructor has an allocator-extended
// (`bsl::allocator_arg_t`-leading) counterpart, `allocator_type` and
// `get_allocator` are present, and the BDE conventions apply: the copy
// constructor uses the currently installed default allocator while the move
// constructor propagates the source's.  Case 13 is dedicated to that, and the
// allocator-aware forms are also exercised alongside the plain ones in the
// cases that introduce each operation.
//
// Every type in this component works in every language mode BDE supports, so
// this driver is written in the C++03 dialect.  Two signatures differ there
// and the driver accounts for both: the
// move operations take a `bslmf::MovableRef` (which *is* an rvalue reference
// in C++11 and later, so cases 3 and 11 run in every mode through
// `bslmf::MovableRefUtil::move`), and only the two lvalue `error` overloads
// exist, the rvalue-qualified pair being behind
// `BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS`.  Initializer lists,
// `noexcept`, `constexpr`, and CTAD each have their own
// `BSLS_COMPILERFEATURES_SUPPORT_*` guard as well.
//
// A form that C++03 forces on the caller is checked in every mode, not only in
// C++03, because such a form is a restriction and has to keep working when the
// same source is later compiled as C++11 or newer.  Case 4 therefore reads the
// error off an rvalue object in both spellings: the C++03 one everywhere, and
// the one that names the returned rvalue reference only where ref-qualifiers
// exist.  See {Pre-C++20 Differences} in `bslstl_expected.h` for the
// exceptions.
//
// Primary Manipulator:
//  * template <class G> explicit unexpected(G&&);
//
// Basic Accessor:
//  * const t_ERROR_TYPE& error() const&;
//
// Global Concerns:
//  * No operation allocates from the default allocator unless it is
//    documented to do so.
//  * No memory is leaked by any operation.
//  * ACCESSOR methods are declared `const`.
// ----------------------------------------------------------------------------
// TYPES
// [13] typedef bsl::allocator<> allocator_type;
//
// CREATORS
// [ 2] template <class G> explicit unexpected(G&&);
// [ 2] ~unexpected();
// [ 7] unexpected(const unexpected&);
// [ 7] unexpected(allocator_arg_t, allocator_type, const unexpected&);
// [11] unexpected(MovableRef<unexpected>);
// [11] unexpected(allocator_arg_t, allocator_type, MovableRef<unexpected>);
// [12] template <class... A> explicit unexpected(in_place_t, A&&...);
// [12] template <class L, class... A> unexpected(in_place_t, il<L>, A&&...);
// [13] template <class G> unexpected(allocator_arg_t, alloc, G&&);
// [13] template <class... A> unexpected(allocator_arg_t, alloc, ip_t, A&&...);
// [13] unexpected(allocator_arg_t, alloc, in_place_t, il<L>, A&&...);
//
// MANIPULATORS
// [ 9] unexpected& operator=(const unexpected&);
// [11] unexpected& operator=(MovableRef<unexpected>);
// [ 8] void swap(unexpected&);
// [ 4] t_ERROR_TYPE&  error() &;
// [ 4] t_ERROR_TYPE&& error() &&;
// [ 4] t_ERROR_TYPE&  error();               // C++03
//
// ACCESSORS
// [ 4] const t_ERROR_TYPE&  error() const&;
// [ 4] const t_ERROR_TYPE&& error() const&&;
// [ 4] const t_ERROR_TYPE&  error() const;   // C++03
// [ 4] allocator_type get_allocator() const;
//
// FREE FUNCTIONS
// [ 8] void swap(unexpected&, unexpected&);
// [ 6] bool operator==(const unexpected&, const unexpected<G>&);
// [ 6] bool operator!=(const unexpected&, const unexpected<G>&);
// ----------------------------------------------------------------------------
// [ 1] BREATHING TEST
// [ 3] TEST APPARATUS
// [ 5] PRINT AND OUTPUT OPERATOR: not applicable
// [10] BDEX STREAMING: not applicable (not `bslx`-aware)
// [14] `bsl::unexpect_t` AND `bsl::unexpect`
// [15] CONCERN: `noexcept` SPECIFICATIONS
// [16] CONCERN: `constexpr` USABILITY
// [17] CONCERN: CLASS TEMPLATE ARGUMENT DEDUCTION
// [18] CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
// [19] CONCERN: FORWARDING-REFERENCE ARGUMENTS ARE COPIED OR MOVED
// [20] USAGE EXAMPLE
// [ *] CONCERN: no operation allocates from the default allocator unless
//      documented (enforced globally in `main`, and specifically in case 13)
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

#define RUN_EACH_TYPE BSLTF_TEMPLATETESTFACILITY_RUN_EACH_TYPE

// ============================================================================
//                         USING DECLARATIONS
// ----------------------------------------------------------------------------

using namespace BloombergLP;

                        // ==========================
                        // ALLOCATOR-TRAIT TEST HELPER
                        // ==========================

/// This test trait has a `value` of `true` if the specified `t_TYPE` has a
/// member type named `allocator_type`, and `false` otherwise.  An
/// allocator-aware `bsl::unexpected` has that member and a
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
    static const bool value = sizeof(test<t_TYPE>(0)) == sizeof(YesType);
};

template <class t_TYPE>
const bool HasAllocatorType<t_TYPE>::value;

typedef bslmf::MovableRefUtil MoveUtil;

// ============================================================================
//                              TEST APPARATUS
// ----------------------------------------------------------------------------

namespace {

                            // =================
                            // class ErrorRecord
                            // =================

/// A non-allocator-aware error type that counts the constructions, copies,
/// moves, and destructions it takes part in, so that the test driver can
/// verify that an operation copies or moves exactly as often as it should.
/// Case 3 tests this class.  Note that only the integer `value` passed to the
/// constructor is part of the value of the object.

class ErrorRecord {

    // DATA
    int  d_value;
    bool d_movedFrom;

  public:
    // CLASS DATA
    static int s_numConstructions;
    static int s_numCopyConstructions;
    static int s_numMoveConstructions;
    static int s_numCopyAssignments;
    static int s_numMoveAssignments;
    static int s_numDestructions;

    // CLASS METHODS

    /// Set all of the counters maintained by this class to 0.
    static void resetCounters()
    {
        s_numConstructions     = 0;
        s_numCopyConstructions = 0;
        s_numMoveConstructions = 0;
        s_numCopyAssignments   = 0;
        s_numMoveAssignments   = 0;
        s_numDestructions      = 0;
    }

    /// Return the number of objects of this class that are currently alive.
    static int numAlive()
    {
        return s_numConstructions + s_numCopyConstructions +
               s_numMoveConstructions - s_numDestructions;
    }

    // CREATORS

    /// Create an `ErrorRecord` having the specified `value` and
    /// `false == isMovedFrom()`.
    explicit ErrorRecord(int value)
    : d_value(value)
    , d_movedFrom(false)
    {
        ++s_numConstructions;
    }

    /// Create an `ErrorRecord` having the same value as the specified
    /// `original`.  `original`'s `isMovedFrom()` state remains unchanged.
    ErrorRecord(const ErrorRecord& original)
    : d_value(original.d_value)
    , d_movedFrom(false)
    {
        ++s_numCopyConstructions;
    }

    /// Create an `ErrorRecord` having the value moved from the specified
    /// `original`.  The `original` is left in a valid state with
    /// `true == original.isMovedFrom()`
    ErrorRecord(bslmf::MovableRef<ErrorRecord> original)
                                                         BSLS_KEYWORD_NOEXCEPT
    : d_value(MoveUtil::access(original).d_value)
    , d_movedFrom(false)
    {
        MoveUtil::access(original).d_movedFrom = true;
        ++s_numMoveConstructions;
    }

    /// Destroy this object.
    ~ErrorRecord() { ++s_numDestructions; }

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs` object, and
    /// return a non-`const` reference to this object. `rhs`'s `isMovedFrom()`
    /// state remains unchanged.
    ErrorRecord& operator=(const ErrorRecord& rhs)
    {
        d_value     = rhs.d_value;
        d_movedFrom = false;
        ++s_numCopyAssignments;
        return *this;
    }

    /// Assign to this object the value of the specified `rhs` object, and
    /// return a non-`const` reference to this object.  The `rhs` is left in a
    /// valid state with `true == rhs.isMovedFrom()`
    ErrorRecord& operator=(bslmf::MovableRef<ErrorRecord> rhs)
                                                         BSLS_KEYWORD_NOEXCEPT
    {
        ErrorRecord& lvalue = MoveUtil::access(rhs);

        d_value            = lvalue.d_value;
        d_movedFrom        = false;
        lvalue.d_movedFrom = true;
        ++s_numMoveAssignments;
        return *this;
    }

    /// Set the value of this object to the specified `value`.
    void setValue(int value) { d_value = value; }

    // ACCESSORS

    /// Return `true` if this object has been moved from.
    bool isMovedFrom() const { return d_movedFrom; }

    /// Return the value of this object.
    int value() const { return d_value; }
};

int ErrorRecord::s_numConstructions     = 0;
int ErrorRecord::s_numCopyConstructions = 0;
int ErrorRecord::s_numMoveConstructions = 0;
int ErrorRecord::s_numCopyAssignments   = 0;
int ErrorRecord::s_numMoveAssignments   = 0;
int ErrorRecord::s_numDestructions      = 0;

bool operator==(const ErrorRecord& lhs, const ErrorRecord& rhs)
{
    return lhs.value() == rhs.value();
}

bool operator!=(const ErrorRecord& lhs, const ErrorRecord& rhs)
{
    return lhs.value() != rhs.value();
}

                          // =====================
                          // class AllocatingError
                          // =====================

/// An allocator-aware error type, written in the C++03 dialect so that this
/// driver exercises the allocator behavior in every language mode.  Case 3
/// tests this class.
class AllocatingError {

    // DATA
    bslma::Allocator *d_allocator_p;  // held, not owned
    int              *d_value_p;      // owned

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocatingError,
                                   bslma::UsesBslmaAllocator);

    // CREATORS

    /// Create an `AllocatingError` having the specified `value`, using the
    /// optionally specified `basicAllocator` to supply memory.  If
    /// `basicAllocator` is 0, the currently installed default allocator is
    /// used.
    explicit AllocatingError(int value, bslma::Allocator *basicAllocator = 0)
    : d_allocator_p(bslma::Default::allocator(basicAllocator))
    , d_value_p(0)
    {
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = value;
    }

    /// Create an `AllocatingError` having the same value as the specified
    /// `original` object.  Optionally specify an `allocator` (e.g., the
    /// address of a `bslma::Allocator` object) to supply memory; otherwise,
    /// the default allocator is used.
    AllocatingError(const AllocatingError&  original,
                    bslma::Allocator       *basicAllocator = 0)
    : d_allocator_p(bslma::Default::allocator(basicAllocator))
    , d_value_p(0)
    {
        d_value_p  = static_cast<int *>(d_allocator_p->allocate(sizeof(int)));
        *d_value_p = *original.d_value_p;
    }

    /// Destroy this object.
    ~AllocatingError() { d_allocator_p->deallocate(d_value_p); }

    // MANIPULATORS

    /// Assign to this object the value of the specified `rhs` object, and
    /// return a non-`const` reference to this object.
    AllocatingError& operator=(const AllocatingError& rhs)
    {
        *d_value_p = *rhs.d_value_p;
        return *this;
    }

    /// Exchange the value of this object with that of the specified `other`.
    /// Note that, as the allocators are *not* exchanged, this models a type
    /// whose `swap` is valid only between objects with equal allocators.
    void swap(AllocatingError& other)
    {
        const int tmp   = *d_value_p;
        *d_value_p      = *other.d_value_p;
        *other.d_value_p = tmp;
    }

    // ACCESSORS

    /// Return the allocator used by this object to supply memory.
    bslma::Allocator *allocator() const { return d_allocator_p; }

    /// Return the value of this object.
    int value() const { return *d_value_p; }
};

bool operator==(const AllocatingError& lhs, const AllocatingError& rhs)
{
    return lhs.value() == rhs.value();
}

bool operator!=(const AllocatingError& lhs, const AllocatingError& rhs)
{
    return lhs.value() != rhs.value();
}

void swap(AllocatingError& a, AllocatingError& b)
{
    a.swap(b);
}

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
void emplaceTestValue(bsltf::CopyMoveTracker *address,
                      int                     ,
                      bslma::Allocator       *)
{
    ::new (static_cast<void *>(address)) bsltf::CopyMoveTracker();
}

/// Create at the specified `address` a `bsltf::EmplacableTestType` from its
/// first `identifier` constructor arguments, the first of which is
/// `identifier` itself, as `TemplateTestFacility::emplace` does; that is the
/// value `TemplateTestFacility::getIdentifier` maps back to `identifier`.
/// The behavior is undefined unless `0 <= identifier <= 4`.  Note that
/// `TemplateTestFacility::emplace` is not used: it passes each argument as a
/// `bslmf::MovableRef` to a by-value parameter, a conversion that Sun Studio
/// finds ambiguous in C++03.  Temporaries need no conversion.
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
/// `identifier`.  The `unexpected` object itself uses the default allocator,
/// so any two objects this creates can be swapped.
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

/// Return the identifier of the value of the specified `object`, which must
/// have been created by `emplaceTestValue` or be a copy of such an object.
template <class TYPE>
int testValueId(const TYPE& object)
{
    return bsltf::TemplateTestFacility::getIdentifier(object);
}

/// Return 0.  A `bsltf::CopyMoveTracker` has no value, so every object has
/// the same identifier.
int testValueId(const bsltf::CopyMoveTracker&)
{
    return 0;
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

                     // ==================================
                     // exerciseAllOperations<TYPE>, parts
                     // ==================================

// Each function below exercises one group of the members of
// `bsl::unexpected<TYPE>`, checking that every object it creates holds the
// error it was given; the specified `name` identifies `TYPE` in any failure.
// Each takes a trailing `bsl::integral_constant` saying whether `TYPE`
// supports what the group needs, and its `bsl::false_type` overload does
// nothing.  The allocator-extended constructors are exercised only for an
// allocator-aware `TYPE`, with the specified `oa`, and check that the object
// uses it.

/// Exercise the allocator-extended constructors that copy the specified
/// `value` or `source`.
template <class TYPE>
void exerciseAllocatorCopyingConstructors(
                                  const char                   *name,
                                  const TYPE&                   value,
                                  const bsl::unexpected<TYPE>&  source,
                                  bslma::TestAllocator         *oa,
                                  bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    const int VID = testValueId(value);
    const int SID = testValueId(source);

    const Obj A(bsl::allocator_arg, oa, value);
    const Obj B(bsl::allocator_arg, oa, bsl::in_place, value);
    const Obj C(bsl::allocator_arg, oa, source);

    ASSERTV(name, VID, testValueId(A), VID == testValueId(A));
    ASSERTV(name, VID, testValueId(B), VID == testValueId(B));
    ASSERTV(name, SID, testValueId(C), SID == testValueId(C));

    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
    ASSERTV(name, oa == C.get_allocator().mechanism());
}

template <class TYPE>
void exerciseAllocatorCopyingConstructors(const char *,
                                          const TYPE&,
                                          const bsl::unexpected<TYPE>&,
                                          bslma::TestAllocator *,
                                          bsl::false_type)
{
}

/// Exercise the constructors that copy an error or an `unexpected`.
template <class TYPE>
void exerciseCopyingConstructors(const char           *name,
                                 bslma::TestAllocator *oa,
                                 bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<TYPE> value(1, oa);
    TestValueHolder<Obj>  source(2, oa);
    const TYPE&           V   = value.object();
    const Obj&            S   = source.object();
    const int             VID = testValueId(V);
    const int             SID = testValueId(S);

    const Obj A(V);
    const Obj B(bsl::in_place, V);
    const Obj C(S);

    ASSERTV(name, VID, testValueId(A), VID == testValueId(A));
    ASSERTV(name, VID, testValueId(B), VID == testValueId(B));
    ASSERTV(name, SID, testValueId(C), SID == testValueId(C));

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CTAD
    bsl::unexpected D(V);
    ASSERTV(name, (bsl::is_same<Obj, decltype(D)>::value));
    ASSERTV(name, VID, testValueId(D), VID == testValueId(D));
#endif

    exerciseAllocatorCopyingConstructors(
                            name,
                            V,
                            S,
                            oa,
                            typename bslma::UsesBslmaAllocator<TYPE>::type());
}

template <class TYPE>
void exerciseCopyingConstructors(const char *,
                                 bslma::TestAllocator *,
                                 bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that move an error or an
/// `unexpected`.
template <class TYPE>
void exerciseAllocatorMovingConstructors(const char           *name,
                                         bslma::TestAllocator *oa,
                                         bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<TYPE> value1(1, oa);
    TestValueHolder<TYPE> value2(2, oa);
    TestValueHolder<Obj>  source(3, oa);
    const int             ID1 = testValueId(value1.object());
    const int             ID2 = testValueId(value2.object());
    const int             ID3 = testValueId(source.object());

    const Obj A(bsl::allocator_arg, oa, MoveUtil::move(value1.object()));
    const Obj B(bsl::allocator_arg,
                oa,
                bsl::in_place,
                MoveUtil::move(value2.object()));
    const Obj C(bsl::allocator_arg, oa, MoveUtil::move(source.object()));

    ASSERTV(name, ID1, testValueId(A), ID1 == testValueId(A));
    ASSERTV(name, ID2, testValueId(B), ID2 == testValueId(B));
    ASSERTV(name, ID3, testValueId(C), ID3 == testValueId(C));

    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
    ASSERTV(name, oa == C.get_allocator().mechanism());
}

template <class TYPE>
void exerciseAllocatorMovingConstructors(const char *,
                                         bslma::TestAllocator *,
                                         bsl::false_type)
{
}

/// Exercise the constructors that move an error or an `unexpected`.
template <class TYPE>
void exerciseMovingConstructors(const char           *name,
                                bslma::TestAllocator *oa,
                                bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<TYPE> value1(1, oa);
    TestValueHolder<TYPE> value2(2, oa);
    TestValueHolder<Obj>  source(3, oa);
    const int             ID1 = testValueId(value1.object());
    const int             ID2 = testValueId(value2.object());
    const int             ID3 = testValueId(source.object());

    const Obj A(MoveUtil::move(value1.object()));
    const Obj B(bsl::in_place, MoveUtil::move(value2.object()));
    const Obj C(MoveUtil::move(source.object()));

    ASSERTV(name, ID1, testValueId(A), ID1 == testValueId(A));
    ASSERTV(name, ID2, testValueId(B), ID2 == testValueId(B));
    ASSERTV(name, ID3, testValueId(C), ID3 == testValueId(C));

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CTAD
    TestValueHolder<TYPE> value4(4, oa);
    const int             ID4 = testValueId(value4.object());

    bsl::unexpected D(std::move(value4.object()));
    ASSERTV(name, (bsl::is_same<Obj, decltype(D)>::value));
    ASSERTV(name, ID4, testValueId(D), ID4 == testValueId(D));
#endif

    exerciseAllocatorMovingConstructors<TYPE>(
                            name,
                            oa,
                            typename bslma::UsesBslmaAllocator<TYPE>::type());
}

template <class TYPE>
void exerciseMovingConstructors(const char *,
                                bslma::TestAllocator *,
                                bsl::false_type)
{
}

/// Exercise the allocator-extended constructors that build the error from
/// an `int`.
template <class TYPE>
void exerciseAllocatorIntConstructors(const char           *name,
                                      bslma::TestAllocator *oa,
                                      bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    const Obj A(bsl::allocator_arg, oa, 3);
    const Obj B(bsl::allocator_arg, oa, bsl::in_place, 4);

    ASSERTV(name, testValueId(A), 3 == testValueId(A));
    ASSERTV(name, testValueId(B), 4 == testValueId(B));

    ASSERTV(name, oa == A.get_allocator().mechanism());
    ASSERTV(name, oa == B.get_allocator().mechanism());
}

template <class TYPE>
void exerciseAllocatorIntConstructors(const char *,
                                      bslma::TestAllocator *,
                                      bsl::false_type)
{
}

/// Exercise the constructors that build the error from an `int`.
template <class TYPE>
void exerciseIntConstructors(const char           *name,
                             bslma::TestAllocator *oa,
                             bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    const Obj A(1);
    const Obj B(bsl::in_place, 2);

    ASSERTV(name, testValueId(A), 1 == testValueId(A));
    ASSERTV(name, testValueId(B), 2 == testValueId(B));

    exerciseAllocatorIntConstructors<TYPE>(
                            name,
                            oa,
                            typename bslma::UsesBslmaAllocator<TYPE>::type());
}

template <class TYPE>
void exerciseIntConstructors(const char *,
                             bslma::TestAllocator *,
                             bsl::false_type)
{
}

/// Exercise the allocator-extended constructor that value-initializes the
/// error.
template <class TYPE>
void exerciseAllocatorDefaultConstructor(const char           *name,
                                         bslma::TestAllocator *oa,
                                         bsl::true_type)
{
    const bsl::unexpected<TYPE> A(bsl::allocator_arg, oa, bsl::in_place);

    ASSERTV(name, oa == A.get_allocator().mechanism());
}

template <class TYPE>
void exerciseAllocatorDefaultConstructor(const char *,
                                         bslma::TestAllocator *,
                                         bsl::false_type)
{
}

/// Exercise the constructor that value-initializes the error.
template <class TYPE>
void exerciseDefaultConstructor(const char           *name,
                                bslma::TestAllocator *oa,
                                bsl::true_type)
{
    const bsl::unexpected<TYPE> A(bsl::in_place);
    (void)A;

    exerciseAllocatorDefaultConstructor<TYPE>(
                            name,
                            oa,
                            typename bslma::UsesBslmaAllocator<TYPE>::type());
}

template <class TYPE>
void exerciseDefaultConstructor(const char *,
                                bslma::TestAllocator *,
                                bsl::false_type)
{
}

/// Exercise the copy-assignment operator.
template <class TYPE>
void exerciseCopyAssignment(const char           *name,
                            bslma::TestAllocator *oa,
                            bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<Obj> target(1, oa);
    TestValueHolder<Obj> source(2, oa);
    Obj&                 mX  = target.object();
    const Obj&           Y   = source.object();
    const int            YID = testValueId(Y);

    Obj& result = (mX = Y);

    ASSERTV(name, &mX == &result);
    ASSERTV(name, YID, testValueId(mX), YID == testValueId(mX));
}

template <class TYPE>
void exerciseCopyAssignment(const char *,
                            bslma::TestAllocator *,
                            bsl::false_type)
{
}

/// Exercise the move-assignment operator.
template <class TYPE>
void exerciseMoveAssignment(const char           *name,
                            bslma::TestAllocator *oa,
                            bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<Obj> target(1, oa);
    TestValueHolder<Obj> source(2, oa);
    Obj&                 mX  = target.object();
    const int            YID = testValueId(source.object());

    Obj& result = (mX = MoveUtil::move(source.object()));

    ASSERTV(name, &mX == &result);
    ASSERTV(name, YID, testValueId(mX), YID == testValueId(mX));
}

template <class TYPE>
void exerciseMoveAssignment(const char *,
                            bslma::TestAllocator *,
                            bsl::false_type)
{
}

/// Exercise the member and free `swap` functions.
template <class TYPE>
void exerciseSwap(const char *name, bslma::TestAllocator *oa, bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<Obj> a(1, oa);
    TestValueHolder<Obj> b(2, oa);
    Obj&                 mA  = a.object();
    Obj&                 mB  = b.object();
    const int            AID = testValueId(mA);
    const int            BID = testValueId(mB);

    mA.swap(mB);
    ASSERTV(name, BID == testValueId(mA));
    ASSERTV(name, AID == testValueId(mB));

    swap(mA, mB);
    ASSERTV(name, AID == testValueId(mA));
    ASSERTV(name, BID == testValueId(mB));
}

template <class TYPE>
void exerciseSwap(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise the equality-comparison operators.
template <class TYPE>
void exerciseEquality(const char           *name,
                      bslma::TestAllocator *oa,
                      bsl::true_type)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<Obj> a(1, oa);
    TestValueHolder<Obj> b(2, oa);
    const Obj&           A = a.object();
    const Obj&           B = b.object();

    // `CopyMoveTracker` objects all compare equal, and have equal identifiers.
    const bool EQUAL = testValueId(A) == testValueId(B);

    ASSERTV(name,          A == A);
    ASSERTV(name,        !(A != A));
    ASSERTV(name, EQUAL == (A == B));
    ASSERTV(name, EQUAL == !(A != B));
}

template <class TYPE>
void exerciseEquality(const char *, bslma::TestAllocator *, bsl::false_type)
{
}

/// Exercise the `error` accessors, which every `TYPE` supports.
template <class TYPE>
void exerciseErrorAccessors(const char *name, bslma::TestAllocator *oa)
{
    typedef bsl::unexpected<TYPE> Obj;

    TestValueHolder<Obj> holder(1, oa);
    Obj&                 mX = holder.object();
    const Obj&           X  = mX;
    const int            ID = testValueId(X.error());

    ASSERTV(name, ID == testValueId(mX.error()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    ASSERTV(name, ID == testValueId(std::move(mX).error()));
    ASSERTV(name, ID == testValueId(std::move(X).error()));
#endif
}

                        // ===========================
                        // exerciseAllOperations<TYPE>
                        // ===========================

/// Exercise every public member of `bsl::unexpected<TYPE>`, and the free
/// functions that operate on it, that the (template parameter) `TYPE`
/// supports, checking that each object holds the error it was given.  The
/// `initializer_list` constructors are not exercised: no `bsltf` test type
/// can be built from an `initializer_list`.
template <class TYPE>
void exerciseAllOperations()
{
    typedef TestTypeCapabilities<TYPE> Caps;

    checkTestTypeCapabilities<TYPE>();

    const char *NAME = bsls::NameOf<TYPE>().name();

    bslma::TestAllocator oa("object");

    exerciseCopyingConstructors<TYPE>(NAME,
                                      &oa,
                                      typename Caps::CopyConstructible());
    exerciseMovingConstructors<TYPE>(NAME,
                                     &oa,
                                     typename Caps::MoveConstructible());
    exerciseIntConstructors<TYPE>(NAME,
                                  &oa,
                                  typename Caps::ConstructibleFromInt());
    exerciseDefaultConstructor<TYPE>(NAME,
                                     &oa,
                                     typename Caps::DefaultConstructible());

    exerciseCopyAssignment<TYPE>(NAME, &oa, typename Caps::CopyAssignable());
    exerciseMoveAssignment<TYPE>(NAME, &oa, typename Caps::MoveAssignable());
    exerciseSwap<TYPE>(NAME, &oa, typename Caps::Swappable());

    exerciseErrorAccessors<TYPE>(NAME, &oa);
    exerciseEquality<TYPE>(NAME, &oa, typename Caps::EqualityComparable());
}

                             // ================
                             // class TestDriver
                             // ================

/// This class template provides the test case bodies that are run for each
/// type in a list of test types.
template <class TYPE>
struct TestDriver {
    /// Exercise every operation of `bsl::unexpected<TYPE>`.
    static void testCase18() { exerciseAllOperations<TYPE>(); }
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

/// Call each `bsl::unexpected` constructor that takes a forwarding reference
/// with a `TYPE` that is, in turn, a modifiable lvalue, a `const` lvalue, an
/// lvalue passed through `bslmf::MovableRefUtil::move`, and a temporary, and
/// check that the argument is copied, copied, moved, and -- as
/// `k_TEMPORARY_IS_MOVED` says -- moved or copied, respectively.  `TYPE` must
/// be constructible from `int` and report its state through `movedInto` and
/// `movedFrom`, as `bsltf::MovableTestType` does.  Trace each constructor if
/// the specified `veryVerbose` is `true`.
template <class TYPE>
void testForwarding(bool veryVerbose)
{
    typedef bsl::unexpected<TYPE> Obj;

    if (veryVerbose) printf("\t\t`unexpected(G&&)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a(mY);                  checkForwarded(L_, a.error(), mY, false);
        Obj b(Y);                   checkForwarded(L_, b.error(), Y,  false);
        Obj c(MoveUtil::move(mX));  checkForwarded(L_, c.error(), X,  true);
        Obj d((TYPE(4)));           checkForwardedTemporary(L_, d.error());
    }

    if (veryVerbose) printf("\t\t`unexpected(in_place_t, A&&...)`\n");
    {
        TYPE mX(1);  const TYPE& X = mX;
        TYPE mY(2);  const TYPE  Y(3);

        Obj a(bsl::in_place, mY);
        Obj b(bsl::in_place, Y);
        Obj c(bsl::in_place, MoveUtil::move(mX));
        Obj d(bsl::in_place, TYPE(4));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }
}

/// Call each allocator-extended `bsl::unexpected` constructor that takes a
/// forwarding reference, as `testForwarding` does.  `TYPE` must be
/// allocator-aware, as `bsltf::MovableAllocTestType` is.  Trace each
/// constructor if the specified `veryVerbose` is `true`, and each allocation
/// if the specified `veryVeryVerbose` is `true`.
template <class TYPE>
void testAllocatorExtendedForwarding(bool veryVerbose, bool veryVeryVerbose)
{
    typedef bsl::unexpected<TYPE> Obj;

    bslma::TestAllocator ta("forwarding", veryVeryVerbose);
    bsl::allocator<>     alloc(&ta);

    if (veryVerbose) printf("\t\t`unexpected(allocator_arg_t, alloc, G&&)`\n");
    {
        TYPE mX(1, &ta);  const TYPE& X = mX;
        TYPE mY(2, &ta);  const TYPE  Y(3, &ta);

        Obj a(bsl::allocator_arg, alloc, mY);
        Obj b(bsl::allocator_arg, alloc, Y);
        Obj c(bsl::allocator_arg, alloc, MoveUtil::move(mX));
        Obj d(bsl::allocator_arg, alloc, TYPE(4, &ta));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }

    if (veryVerbose) printf("\t\t`unexpected(allocator_arg_t, alloc,"
                            " in_place_t, A&&...)`\n");
    {
        TYPE mX(1, &ta);  const TYPE& X = mX;
        TYPE mY(2, &ta);  const TYPE  Y(3, &ta);

        Obj a(bsl::allocator_arg, alloc, bsl::in_place, mY);
        Obj b(bsl::allocator_arg, alloc, bsl::in_place, Y);
        Obj c(bsl::allocator_arg, alloc, bsl::in_place, MoveUtil::move(mX));
        Obj d(bsl::allocator_arg, alloc, bsl::in_place, TYPE(4, &ta));

        checkForwarded(L_, a.error(), mY, false);
        checkForwarded(L_, b.error(), Y,  false);
        checkForwarded(L_, c.error(), X,  true);
        checkForwardedTemporary(L_, d.error());
    }
}

}  // close unnamed namespace

// ============================================================================
//                               USAGE EXAMPLE
// ----------------------------------------------------------------------------

namespace {

///Example 1: Tagging a returned error value
///- - - - - - - - - - - - - - - - - - - - -
// Suppose we are writing a type that holds either a result or an error, both
// of which happen to have the same type -- here, `int`.  A constructor taking
// an `int` cannot tell the two apart, so we give the error path a constructor
// taking a `bsl::unexpected<int>` instead; wrapping the error is what
// distinguishes it.  This is precisely how `bsl::expected` uses this
// component.  First, we define the type:
// ```

class IntResult {

    // DATA
    int  d_data;     // the result, or the error code
    bool d_isError;  // `true` if `d_data` is an error code

  public:
    // CREATORS

    /// Create an `IntResult` holding the specified `value`.
    IntResult(int value)                                          // IMPLICIT
    : d_data(value)
    , d_isError(false)
    {
    }

    /// Create an `IntResult` holding the error code carried by the
    /// specified `error`.
    IntResult(const bsl::unexpected<int>& error)                  // IMPLICIT
    : d_data(error.error())
    , d_isError(true)
    {
    }

    // ACCESSORS

    /// Return `true` if this object holds an error code.
    bool isError() const { return d_isError; }

    /// Return the held result or error code.
    int data() const { return d_data; }
};

// ```
// Then, we write a function that returns one or the other.  Note that the
// success path needs no wrapper, and that the `unexpected` object on the
// failure path converts implicitly to the return type:
// ```

IntResult divide(int dividend, int divisor)
{
    if (0 == divisor) {
        return bsl::unexpected<int>(EDOM); // from <errno.h>
    }
    return dividend / divisor;
}

// ```
// Next, we call it and inspect the results:
// ```

void example1()
{
    IntResult good = divide(10, 2);
    ASSERT(!good.isError());
    ASSERT(5 == good.data());

    IntResult bad = divide(10, 0);
    ASSERT(bad.isError());
    ASSERT(EDOM == bad.data());
}

// ```
// Finally, note that an `unexpected` object can also be compared, swapped,
// and -- when its error type is allocator-aware -- constructed with an
// explicit allocator:
// ```

void example2(bslma::Allocator *basicAllocator)
{
    bsl::unexpected<bsl::string> a(bsl::allocator_arg,
                                   basicAllocator,
                                   "disk full");
    ASSERT("disk full" == a.error());
    ASSERT(basicAllocator == a.get_allocator().mechanism());

    bsl::unexpected<bsl::string> b(a);
    ASSERT(a == b);
}

// ```

}  // close unnamed namespace

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
/// An allocator-aware, copyable error type that takes its allocator after a
/// leading `bsl::allocator_arg_t`.
class LeadingAllocError {
    // DATA
    bsl::allocator<char> d_allocator;
    int                  d_value;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(LeadingAllocError,
                                   bslma::UsesBslmaAllocator);
    BSLMF_NESTED_TRAIT_DECLARATION(LeadingAllocError,
                                   bslmf::UsesAllocatorArgT);

    // TYPES
    typedef bsl::allocator<char> allocator_type;

    // CREATORS
    explicit LeadingAllocError(int value = 0) : d_allocator(), d_value(value)
    {
    }

    LeadingAllocError(bsl::allocator_arg_t, allocator_type allocator)
    : d_allocator(allocator)
    , d_value(0)
    {
    }

    LeadingAllocError(bsl::allocator_arg_t,
                      allocator_type allocator,
                      int            value)
    : d_allocator(allocator)
    , d_value(value)
    {
    }

    LeadingAllocError(bsl::allocator_arg_t,
                      allocator_type           allocator,
                      const LeadingAllocError& original)
    : d_allocator(allocator)
    , d_value(original.d_value)
    {
    }

    LeadingAllocError(bsl::allocator_arg_t,
                      allocator_type      allocator,
                      LeadingAllocError&& original)
    : d_allocator(allocator)
    , d_value(original.d_value)
    {
    }

    LeadingAllocError(const LeadingAllocError& original)
    : d_allocator()
    , d_value(original.d_value)
    {
    }

    LeadingAllocError(LeadingAllocError&& original)
    : d_allocator(original.d_allocator)
    , d_value(original.d_value)
    {
    }

    // MANIPULATORS
    LeadingAllocError& operator=(const LeadingAllocError& rhs)
    {
        d_value = rhs.d_value;
        return *this;
    }

    // ACCESSORS
    allocator_type get_allocator() const { return d_allocator; }
    int            value() const { return d_value; }
};

/// An allocator-aware error type that can be neither copied nor moved,
/// taking its allocator after a leading `bsl::allocator_arg_t`.
class AllocImmovableError {
    // DATA
    bsl::allocator<char> d_allocator;
    int                  d_value;

  public:
    // TRAITS
    BSLMF_NESTED_TRAIT_DECLARATION(AllocImmovableError,
                                   bslma::UsesBslmaAllocator);
    BSLMF_NESTED_TRAIT_DECLARATION(AllocImmovableError,
                                   bslmf::UsesAllocatorArgT);

    // TYPES
    typedef bsl::allocator<char> allocator_type;

    // CREATORS
    explicit AllocImmovableError(int value) : d_allocator(), d_value(value) {}

    AllocImmovableError(bsl::allocator_arg_t,
                        allocator_type allocator,
                        int            value)
    : d_allocator(allocator)
    , d_value(value)
    {
    }

    AllocImmovableError(const AllocImmovableError&) = delete;
    AllocImmovableError(AllocImmovableError&&)      = delete;

    // ACCESSORS
    allocator_type get_allocator() const { return d_allocator; }
    int            value() const { return d_value; }
};

/// A non-allocator-aware, move-only error type whose move marks its source.
class NonAllocMoveOnly {
    // DATA
    int d_value;

  public:
    // CREATORS
    explicit NonAllocMoveOnly(int value) : d_value(value) {}

    NonAllocMoveOnly(const NonAllocMoveOnly&) = delete;

    NonAllocMoveOnly(NonAllocMoveOnly&& original) noexcept
    : d_value(original.d_value)
    {
        original.d_value = -1;
    }

    // MANIPULATORS
    NonAllocMoveOnly& operator=(NonAllocMoveOnly&& rhs) noexcept
    {
        d_value     = rhs.d_value;
        rhs.d_value = -1;
        return *this;
    }

    // ACCESSORS
    int value() const { return d_value; }
};

/// Exercise `bsl::unexpected` with error categories the `bsltf` types do not
/// cover: an error that takes its allocator after a leading
/// `bsl::allocator_arg_t`, an allocator-aware immovable error, and a
/// non-allocator-aware move-only error.
void testOtherErrorCategories()
{
    bslma::TestAllocator oa("object");

    {
        bsl::unexpected<LeadingAllocError> mX(bsl::allocator_arg,
                                              &oa,
                                              bsl::in_place,
                                              7);
        ASSERTV(mX.error().value(), 7 == mX.error().value());
        ASSERT(&oa == mX.error().get_allocator().mechanism());

        bsl::unexpected<LeadingAllocError> y(std::move(mX));
        ASSERTV(y.error().value(), 7 == y.error().value());
        ASSERT(&oa == y.error().get_allocator().mechanism());

        bsl::unexpected<LeadingAllocError> z(bsl::allocator_arg, &oa, y);
        ASSERTV(z.error().value(), 7 == z.error().value());
        ASSERT(&oa == z.error().get_allocator().mechanism());
    }
    {
        bsl::unexpected<AllocImmovableError> mX(bsl::allocator_arg,
                                                &oa,
                                                bsl::in_place,
                                                8);
        ASSERTV(mX.error().value(), 8 == mX.error().value());
        ASSERT(&oa == mX.error().get_allocator().mechanism());
#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
        ASSERT(!(std::is_move_constructible<
                              bsl::unexpected<AllocImmovableError> >::value));
#endif
    }
    {
        typedef bsl::unexpected<NonAllocMoveOnly> Obj;

        Obj mX(bsl::in_place, 9);
        Obj mY(std::move(mX));
        ASSERTV(mX.error().value(), -1 == mX.error().value());
        ASSERTV(mY.error().value(),  9 == mY.error().value());
        mX = std::move(mY);
        ASSERTV(mX.error().value(),  9 == mX.error().value());
        ASSERTV(mY.error().value(), -1 == mY.error().value());
        swap(mX, mY);
        ASSERTV(mY.error().value(),  9 == mY.error().value());
    }

    ASSERTV(oa.numBlocksInUse(), 0 == oa.numBlocksInUse());
}
#endif

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
/// A move-only test type, for checking the special-member traits of
/// `bsl::unexpected<MoveOnly>`.
struct MoveOnly {
    explicit MoveOnly(int) {}
    MoveOnly(MoveOnly&&) = default;
    MoveOnly& operator=(MoveOnly&&) = default;
};

/// A test type that can be neither copied nor moved.
struct Immovable {
    explicit Immovable(int) {}
    Immovable(const Immovable&) = delete;
    Immovable& operator=(const Immovable&) = delete;
};
#endif

// ============================================================================
//                                MAIN PROGRAM
// ----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    int test            = argc > 1 ? atoi(argv[1]) : 0;
    int verbose         = argc > 2;
    int veryVerbose     = argc > 3;
    int veryVeryVerbose = argc > 4;
    (void)veryVerbose;

    printf("TEST " __FILE__ " CASE %d\n", test);

    // CONCERN: `BSLS_REVIEW` failures should lead to test failures.
    bsls::ReviewFailureHandlerGuard reviewGuard(&bsls::Review::failByAbort);

    bslma::TestAllocator globalAllocator("global", veryVeryVerbose);
    bslma::Default::setGlobalAllocator(&globalAllocator);

    bslma::TestAllocator         defaultAllocator("default", veryVeryVerbose);
    bslma::DefaultAllocatorGuard defaultGuard(&defaultAllocator);

    switch (test) {
      case 0:  // Zero is always the leading case.
      case 20: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE
        //
        // Concerns:
        // 1. The usage example provided in the component header file compiles,
        //    links, and runs as shown.
        //
        // Plan:
        // 1. Incorporate the usage example from the header into the test
        //    driver, remove leading comment characters, and replace `assert`
        //    with `ASSERT`.  (C-1)
        //
        // Testing:
        //   USAGE EXAMPLE
        // --------------------------------------------------------------------

        if (verbose) printf("\nUSAGE EXAMPLE"
                            "\n=============\n");

        bslma::TestAllocator ta("usage", veryVeryVerbose);

        example1();
        example2(&ta);

        ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
      } break;
      case 19: {
        // --------------------------------------------------------------------
        // CONCERN: FORWARDING-REFERENCE ARGUMENTS ARE COPIED OR MOVED
        //
        // Concerns:
        // 1. A constructor that takes a forwarding reference copies an lvalue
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
        //    `bsltf::MovableAllocTestType`, call each constructor that takes
        //    a forwarding reference with a modifiable lvalue, a `const`
        //    lvalue, a moved lvalue, and a temporary `T`.  Check, through
        //    `movedInto` and `movedFrom`, whether the argument was copied or
        //    moved.  (C-1..4)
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
                                                             veryVeryVerbose);
      } break;
      case 18: {
        // --------------------------------------------------------------------
        // CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
        //
        // Concerns:
        // 1. Every public member of `unexpected<t_ERROR_TYPE>`, and every free
        //    function that operates on it, compiles and behaves as documented
        //    for each `bsltf` test type, including the awkward ones: types
        //    that allocate, that are only movable or cannot be moved at all,
        //    that are not assignable or swappable, that cannot be default
        //    constructed or compared, and that overload unusual operators.
        // 2. The allocator-extended constructors use the supplied allocator.
        // 3. An operation the error type cannot support is simply not offered,
        //    rather than failing to compile when the class is instantiated.
        // 4. An error that takes its allocator after a leading
        //    `bsl::allocator_arg_t` receives the supplied allocator; an
        //    allocator-aware immovable error can be built with one; and a
        //    non-allocator-aware move-only error can be moved, assigned, and
        //    swapped.  The `bsltf` types cover none of these.
        //
        // Plan:
        // 1. For each `bsltf` test type, call `exerciseAllOperations`, which
        //    calls every public member and free function that the type
        //    supports, checks that each object holds the error it was given,
        //    and checks the allocator of each object made with an
        //    allocator-extended constructor.  (C-1..3)
        // 2. Build, move, and copy with an allocator `unexpected` objects
        //    holding `LeadingAllocError`; build one holding
        //    `AllocImmovableError`; and move, move-assign, and swap one
        //    holding `NonAllocMoveOnly`.  (C-4)
        //
        // Note that `bsltf::StdAllocTestType<bsl::allocator<int> >` is
        // excluded.  It declares a `bsl::allocator` as its `allocator_type`,
        // but has no `get_allocator`, so it does not follow the model the
        // move constructor and `get_allocator` rely on to find the allocator
        // of the error.  `bsltf::StdAllocTestType` is exercised with a
        // standard-style allocator instead.
        //
        // Testing:
        //   CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: EVERY OPERATION WORKS FOR EVERY"
                            " `bsltf` TEST TYPE"
                            "\n========================================"
                            "==================\n");

        RUN_EACH_TYPE(TestDriver,
                      testCase18,
                      BSLTF_TEMPLATETESTFACILITY_TEST_TYPES_USER_DEFINED);

        RUN_EACH_TYPE(TestDriver,
                      testCase18,
                      BSLTF_TEMPLATETESTFACILITY_TEST_TYPES_AWKWARD);

        RUN_EACH_TYPE(TestDriver,
                      testCase18,
                      bsltf::AllocArgumentType<1>,
                      bsltf::AllocEmplacableTestType,
                      bsltf::ArgumentType<1>,
                      bsltf::ConvertibleValueWrapper<int>,
                      bsltf::CopyMoveTracker,
                      bsltf::EmplacableTestType,
                      bsltf::MoveOnlyAllocTestType,
                      bsltf::NonCopyConstructibleTestType,
                      bsltf::NonOptionalAllocTestType,
                      bsltf::StdAllocTestType<bsltf::StdTestAllocator<int> >,
                      bsltf::WellBehavedMoveOnlyAllocTestType);

#ifdef BSLS_COMPILERFEATURES_SUPPORT_RVALUE_REFERENCES
        // C-4: error categories the `bsltf` types do not cover.

        if (verbose) printf("\tother error categories\n");

        testOtherErrorCategories();
#endif
      } break;
      case 17: {
        // --------------------------------------------------------------------
        // CONCERN: CLASS TEMPLATE ARGUMENT DEDUCTION
        //
        // Concerns:
        // 1. The deduction guide deduces `t_ERROR_TYPE` from the argument of
        //    the value constructor.
        //
        // Plan:
        // 1. Construct `bsl::unexpected` objects from an `int` and from a
        //    `double` without naming the template argument, and verify the
        //    deduced type with `bsl::is_same`.  (C-1)
        //
        // Testing:
        //   CONCERN: CLASS TEMPLATE ARGUMENT DEDUCTION
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: CLASS TEMPLATE ARGUMENT DEDUCTION"
                            "\n==========================================\n");

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CTAD
        {
            bsl::unexpected mX(42);
            ASSERT((bsl::is_same<decltype(mX),
                                 bsl::unexpected<int> >::value));
            ASSERTV(mX.error(), 42 == mX.error());

            bsl::unexpected mY(3.5);
            ASSERT((bsl::is_same<decltype(mY),
                                 bsl::unexpected<double> >::value));
            ASSERTV(mY.error(), 3.5 == mY.error());
        }
#else
        if (verbose) printf("\tnot supported in this language mode\n");
#endif
      } break;
      case 16: {
        // --------------------------------------------------------------------
        // CONCERN: `constexpr` USABILITY
        //
        // Concerns:
        // 1. A `bsl::unexpected` with a non-allocator-aware error type is a
        //    literal type: it can be created, copied, compared, and read
        //    during constant evaluation.
        // 2. The `swap` member is usable in a constant expression in C++20
        //    and later, where `std::swap` itself is `constexpr`.
        // 3. `bsl::unexpect` is a constant.
        //
        // Plan:
        // 1. Perform each of the operations above in a `static_assert` or in
        //    the initializer of a `constexpr` variable, which forces constant
        //    evaluation.  (C-1..3)
        //
        // Testing:
        //   CONCERN: `constexpr` USABILITY
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: `constexpr` USABILITY"
                            "\n==============================\n");

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONSTEXPR) &&                       \
    defined(BSLS_COMPILERFEATURES_SUPPORT_CONSTEXPR_CPP14)
        {
            BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::unexpected<int> X(3);
            BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::unexpected<int> Y(X);
            BSLS_KEYWORD_CONSTEXPR_CPP14 bsl::unexpected<int> Z(4);

            BSLMF_ASSERT(3 == X.error());
            BSLMF_ASSERT(3 == Y.error());
            BSLMF_ASSERT(X == Y);
            BSLMF_ASSERT(X != Z);
        }
#else
        if (verbose) printf("\tnot supported in this language mode\n");
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_INLINE_VARIABLES
        {
            BSLS_KEYWORD_CONSTEXPR bsl::unexpect_t TAG = bsl::unexpect;
            (void)TAG;
        }
#endif
      } break;
      case 15: {
        // --------------------------------------------------------------------
        // CONCERN: `noexcept` SPECIFICATIONS
        //
        // Concerns:
        // 1. The move constructor and move-assignment operator are `noexcept`
        //    when the error type is nothrow move constructible.
        // 2. The member and free `swap` are `noexcept` when the error type is
        //    nothrow swappable.
        // 3. All four `error` overloads and `get_allocator` are `noexcept`.
        //
        // Plan:
        // 1. Use `std::is_nothrow_move_constructible` and
        //    `std::is_nothrow_move_assignable` on `bsl::unexpected<int>`.
        //    (C-1)
        // 2. Apply the `noexcept` operator to `swap` calls, to each `error`
        //    overload, and to `get_allocator`.  (C-2..3)
        //
        // Testing:
        //   CONCERN: `noexcept` SPECIFICATIONS
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: `noexcept` SPECIFICATIONS"
                            "\n==================================\n");

#if defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT) &&                        \
    defined(BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY)
        {
            typedef bsl::unexpected<int> Obj;

            ASSERT(std::is_nothrow_move_constructible<Obj>::value);
            ASSERT(std::is_nothrow_move_assignable<Obj>::value);

            Obj        mX(1);
            Obj        mY(2);
            const Obj& X = mX;

            ASSERT(noexcept(mX.swap(mY)));
            {
                using std::swap;
                ASSERT(noexcept(swap(mX, mY)));
            }

            ASSERT(noexcept(mX.error()));
            ASSERT(noexcept(X.error()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT(noexcept(std::move(mX).error()));
            ASSERT(noexcept(std::move(X).error()));
#endif

            bsl::unexpected<bsl::string> mS(bsl::in_place, "s");
            ASSERT(noexcept(mS.get_allocator()));
        }
#else
        if (verbose) printf("\tnot supported in this language mode\n");
#endif
      } break;
      case 14: {
        // --------------------------------------------------------------------
        // `bsl::unexpect_t` AND `bsl::unexpect`
        //
        // Concerns:
        // 1. `bsl::unexpect_t` is an empty tag type that can be copied and
        //    passed by value.
        // 2. `bsl::unexpect` is an object of that type.
        // 3. The tag type carries no state, so passing it costs nothing.
        //
        // Plan:
        // 1. Copy `bsl::unexpect` into a `bsl::unexpect_t` object and copy
        //    that again.  (C-1)
        // 2. Verify with `decltype` that `bsl::unexpect` has type
        //    `const bsl::unexpect_t`.  (C-2)
        // 3. Pass a default-constructed `bsl::unexpect_t` by value to a
        //    function.  (C-3)
        //
        // Testing:
        //   `bsl::unexpect_t` AND `bsl::unexpect`
        // --------------------------------------------------------------------

        if (verbose) printf("\n`bsl::unexpect_t` AND `bsl::unexpect`"
                            "\n=====================================\n");

        {
            bsl::unexpect_t       mTag  = bsl::unexpect;
            const bsl::unexpect_t TAG   = mTag;
            bsl::unexpect_t       mCopy = TAG;
            (void)mCopy;

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
            ASSERT((bsl::is_same<decltype(bsl::unexpect),
                                 const bsl::unexpect_t>::value));
#endif

            // The tag is empty, and `bsl::unexpected` takes it by value.

            const bsl::unexpected<int> X(bsl::in_place, 1);
            ASSERTV(X.error(), 1 == X.error());
        }
      } break;
      case 13: {
        // --------------------------------------------------------------------
        // ALLOCATOR PROPAGATION AND TRAITS
        //
        // Concerns:
        // 1. `bsl::unexpected<E>` declares `allocator_type` and the
        //    `UsesBslmaAllocator` and `UsesAllocatorArgT` traits if -- and
        //    only if -- `E` is allocator-aware.  When `E` is not, the member
        //    is absent rather than present and unusable.
        // 2. The allocator-extended value constructor uses the supplied
        //    allocator for the contained error.
        // 3. The allocator-extended in-place constructors do likewise.
        // 4. `get_allocator` reports the allocator in use.
        // 5. An unextended constructor uses the currently installed default
        //    allocator.
        // 6. Nothing in the allocator-extended forms touches the default
        //    allocator.
        //
        // Plan:
        // 1. Check the traits for `bsl::unexpected<int>` (not AA) and
        //    `bsl::unexpected<AllocatingError>` (AA).  (C-1)
        // 2. Construct with each allocator-extended constructor, supplying a
        //    test allocator, and verify through both `get_allocator` and the
        //    error's own `allocator()` accessor that it was used.  (C-2..4)
        // 3. Construct without an allocator and verify the default allocator
        //    was used.  (C-5)
        // 4. Wrap the allocator-extended constructions in a
        //    `bslma::TestAllocatorMonitor` on the default allocator.  (C-6)
        //
        // Testing:
        //   typedef bsl::allocator<> allocator_type;
        //   template <class G> unexpected(allocator_arg_t, alloc, G&&);
        //   template <class... A> unexpected(allocator_arg_t, alloc, ip_t, A);
        //   unexpected(allocator_arg_t, alloc, in_place_t, il<L>, A&&...);
        // --------------------------------------------------------------------

        if (verbose) printf("\nALLOCATOR PROPAGATION AND TRAITS"
                            "\n================================\n");

        typedef bsl::unexpected<AllocatingError> Obj;

        if (verbose) printf("\ttraits\n");
        {
            ASSERT(!bslma::UsesBslmaAllocator<bsl::unexpected<int> >::value);
            ASSERT(!(bsl::uses_allocator<bsl::unexpected<int>,
                                         bsl::allocator<> >::value));

            // A non-allocator-aware `unexpected` has no `allocator_type` at
            // all, rather than one naming an unusable placeholder.
            ASSERTV(HasAllocatorType<bsl::unexpected<int> >::value,
                    false == HasAllocatorType<bsl::unexpected<int> >::value);

            ASSERT(bslma::UsesBslmaAllocator<Obj>::value);
            ASSERT(bslmf::UsesAllocatorArgT<Obj>::value);
            ASSERT((bsl::uses_allocator<Obj, bsl::allocator<> >::value));
            ASSERT(HasAllocatorType<Obj>::value);
            ASSERT((bsl::is_same<Obj::allocator_type,
                                 bsl::allocator<> >::value));
        }

        if (verbose) printf("\tthe allocator-extended constructors\n");
        {
            bslma::TestAllocator        ta("supplied", veryVeryVerbose);
            bslma::TestAllocatorMonitor dam(&defaultAllocator);
            {
                const AllocatingError ERROR(5);  // uses the default allocator

                // allocator-extended value constructor
                const Obj X(bsl::allocator_arg, &ta, ERROR);
                ASSERTV(X.error().value(), 5 == X.error().value());
                ASSERT(&ta == X.error().allocator());
                ASSERT(&ta == X.get_allocator().mechanism());

                // allocator-extended in-place constructor
                const Obj Y(bsl::allocator_arg, &ta, bsl::in_place, 6);
                ASSERTV(Y.error().value(), 6 == Y.error().value());
                ASSERT(&ta == Y.error().allocator());

                // allocator-extended copy constructor
                const Obj Z(bsl::allocator_arg, &ta, X);
                ASSERTV(Z.error().value(), 5 == Z.error().value());
                ASSERT(&ta == Z.error().allocator());

                // allocator-extended value constructor, from an `int` that
                // `AllocatingError` accepts only explicitly
                const Obj W(bsl::allocator_arg, &ta, 8);
                ASSERTV(W.error().value(), 8 == W.error().value());
                ASSERT(&ta == W.error().allocator());

                // `ERROR` itself came from the default allocator, but nothing
                // the `unexpected` objects did touched it.

                ASSERTV(dam.numBlocksTotalChange(),
                        1 == dam.numBlocksTotalChange());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }

        if (verbose) printf("\tthe unextended constructors\n");
        {
            const Obj X(bsl::in_place, 7);
            ASSERTV(X.error().value(), 7 == X.error().value());
            ASSERT(&defaultAllocator == X.error().allocator());
            ASSERT(&defaultAllocator == X.get_allocator().mechanism());
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        if (verbose) printf("\tthe initializer-list constructor\n");
        {
            bslma::TestAllocator ta("il", veryVeryVerbose);
            {
                const bsl::unexpected<bsl::vector<int> > X(bsl::allocator_arg,
                                                           &ta,
                                                           bsl::in_place,
                                                           {1, 2, 3});
                ASSERTV(X.error().size(), 3u == X.error().size());
                ASSERT(&ta == X.error().get_allocator().mechanism());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
#endif
      } break;
      case 12: {
        // --------------------------------------------------------------------
        // IN-PLACE CONSTRUCTORS
        //
        // Concerns:
        // 1. `unexpected(bsl::in_place_t, ARGS...)` constructs the contained
        //    error directly from the supplied arguments, with no intermediate
        //    error object.
        // 2. The initializer-list overload forwards both the list and any
        //    trailing arguments.
        // 3. Both are `explicit`.
        //
        // Plan:
        // 1. Construct a `bsl::unexpected<bsl::string>` in place from a count
        //    and a character, and an `bsl::unexpected<ErrorRecord>` in place
        //    from an `int`, verifying in the latter case that no copy or move
        //    of `ErrorRecord` took place.  (C-1)
        // 2. Construct a `bsl::unexpected<bsl::vector<int> >` in place from a
        //    braced list.  (C-2)
        // 3. Verify with `bsl::is_convertible` that `bsl::in_place_t` alone
        //    does not convert to `bsl::unexpected`.  (C-3)
        //
        // Testing:
        //   template <class... A> explicit unexpected(in_place_t, A&&...);
        //   template <class L, class... A> unexpected(in_place_t, il<L>, A);
        // --------------------------------------------------------------------

        if (verbose) printf("\nIN-PLACE CONSTRUCTORS"
                            "\n=====================\n");

        if (verbose) printf("\tin-place with arguments\n");
        {
            const bsl::unexpected<bsl::string> X(bsl::in_place, 5, 'x');
            ASSERTV(X.error().c_str(), "xxxxx" == X.error());
        }

        if (verbose) printf("\tno intermediate error object\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::unexpected<ErrorRecord> X(bsl::in_place, 11);
                ASSERTV(X.error().value(), 11 == X.error().value());
                ASSERTV(ErrorRecord::s_numConstructions,
                        1 == ErrorRecord::s_numConstructions);
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        0 == ErrorRecord::s_numCopyConstructions);
                ASSERTV(ErrorRecord::s_numMoveConstructions,
                        0 == ErrorRecord::s_numMoveConstructions);
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_GENERALIZED_INITIALIZERS
        if (verbose) printf("\tin-place with an initializer list\n");
        {
            const bsl::unexpected<bsl::vector<int> > X(bsl::in_place,
                                                       {1, 2, 3, 4});
            ASSERTV(X.error().size(), 4u == X.error().size());
            ASSERT(1 == X.error()[0]);
            ASSERT(4 == X.error()[3]);
        }
#endif

        if (verbose) printf("\tthe in-place constructors are `explicit`\n");
        {
            ASSERT((!bsl::is_convertible<
                        bsl::in_place_t,
                        bsl::unexpected<bsl::string> >::value));
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
        if (verbose) printf("\tconstraints\n");
        {
            // In C++20 the in-place constructors are offered only if the
            // error type is constructible from the arguments.
            typedef bsl::unexpected<int>         Obj;
            typedef bsl::unexpected<bsl::string> AObj;

            ASSERT(!(std::is_constructible<Obj,
                                           bsl::in_place_t,
                                           const char *>::value));
            ASSERT( (std::is_constructible<Obj, bsl::in_place_t, int>::value));
            ASSERT(!(std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           bsl::allocator<>,
                                           bsl::in_place_t,
                                           int *>::value));
            ASSERT( (std::is_constructible<AObj,
                                           bsl::allocator_arg_t,
                                           bsl::allocator<>,
                                           bsl::in_place_t,
                                           const char *>::value));
            ASSERT(!(std::is_constructible<Obj,
                                           bsl::in_place_t,
                                    std::initializer_list<int>&>::value));
        }
#endif
      } break;
      case 11: {
        // --------------------------------------------------------------------
        // MOVE CONSTRUCTOR AND MOVE ASSIGNMENT
        //
        // Concerns:
        // 1. The move constructor produces an object having the value of the
        //    original, moving rather than copying the contained error.
        // 2. The move constructor propagates the allocator of the source
        //    object -- unlike the copy constructor, which uses the default
        //    allocator.
        // 3. The allocator-extended move constructor uses the supplied
        //    allocator instead.
        // 4. Move assignment moves the contained error and leaves the target
        //    with the source's value.
        // 5. Move assignment does not change the target's allocator.
        // 6. Both are available in every language mode: they take a
        //    `bslmf::MovableRef`, which *is* an rvalue reference in C++11 and
        //    later.
        // 7. Move self-assignment leaves the object unchanged.
        //
        // Plan:
        // 1. Move-construct from a `bsl::unexpected<ErrorRecord>` and verify
        //    through the class counters that exactly one move and no copy
        //    took place, and that the source is marked moved-from.  (C-1)
        // 2. Move-construct from an allocator-aware `unexpected` built on a
        //    test allocator and verify that the result reports the same
        //    allocator.  (C-2)
        // 3. Repeat with the allocator-extended move constructor and a second
        //    test allocator.  (C-3)
        // 4. Move-assign and verify the counters and the resulting value.
        //    (C-4)
        // 5. Verify that the target of a move assignment still reports its
        //    original allocator.  (C-5)
        // 6. Reach every move through `bslmf::MovableRefUtil::move`, so that
        //    the case runs in every language mode.  (C-6)
        // 7. Move-assign an object to itself and verify its value, and that
        //    it is marked neither moved-into nor moved-from.  (C-7)
        //
        // Testing:
        //   unexpected(unexpected&&);
        //   unexpected(allocator_arg_t, allocator_type, unexpected&&);
        //   unexpected& operator=(unexpected&&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nMOVE CONSTRUCTOR AND MOVE ASSIGNMENT"
                            "\n====================================\n");

        if (verbose) printf("\tthe error is moved, not copied\n");
        {
            ErrorRecord::resetCounters();
            {
                bsl::unexpected<ErrorRecord> mX(bsl::in_place, 21);

                const bsl::unexpected<ErrorRecord> Y(MoveUtil::move(mX));

                ASSERTV(Y.error().value(), 21 == Y.error().value());
                ASSERTV(ErrorRecord::s_numMoveConstructions,
                        1 == ErrorRecord::s_numMoveConstructions);
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        0 == ErrorRecord::s_numCopyConstructions);
                ASSERT(mX.error().isMovedFrom());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tthe move constructor propagates the "
                            "source allocator\n");
        {
            bslma::TestAllocator ta("source", veryVeryVerbose);
            {
                bsl::unexpected<bsl::string> mX(bsl::allocator_arg,
                                                &ta,
                                                bsl::in_place,
                                                "a string long enough to "
                                                "force an allocation");

                const bsl::unexpected<bsl::string> Y(MoveUtil::move(mX));

                ASSERT(&ta == Y.get_allocator().mechanism());
                ASSERTV(Y.error().c_str(),
                        "a string long enough to force an allocation" ==
                            Y.error());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }

        if (verbose) printf("\tthe allocator-extended move constructor\n");
        {
            bslma::TestAllocator ta("source", veryVeryVerbose);
            bslma::TestAllocator tb("target", veryVeryVerbose);
            {
                bsl::unexpected<bsl::string> mX(bsl::allocator_arg,
                                                &ta,
                                                bsl::in_place,
                                                "transfer");

                const bsl::unexpected<bsl::string> Y(bsl::allocator_arg,
                                                     &tb,
                                                 MoveUtil::move(mX));

                ASSERT(&tb == Y.get_allocator().mechanism());
                ASSERTV(Y.error().c_str(), "transfer" == Y.error());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
            ASSERTV(tb.numBlocksInUse(), 0 == tb.numBlocksInUse());
        }

        if (verbose) printf("\tmove assignment\n");
        {
            ErrorRecord::resetCounters();
            {
                bsl::unexpected<ErrorRecord> mX(bsl::in_place, 31);
                bsl::unexpected<ErrorRecord> mY(bsl::in_place, 32);

                mY = MoveUtil::move(mX);

                ASSERTV(mY.error().value(), 31 == mY.error().value());
                ASSERTV(ErrorRecord::s_numMoveAssignments,
                        1 == ErrorRecord::s_numMoveAssignments);
                ASSERTV(ErrorRecord::s_numCopyAssignments,
                        0 == ErrorRecord::s_numCopyAssignments);
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tmove assignment keeps the target allocator\n");
        {
            bslma::TestAllocator ta("lhs", veryVeryVerbose);
            bslma::TestAllocator tb("rhs", veryVeryVerbose);
            {
                bsl::unexpected<bsl::string> mX(bsl::allocator_arg,
                                                &ta,
                                                bsl::in_place,
                                                "lhs");
                bsl::unexpected<bsl::string> mY(bsl::allocator_arg,
                                                &tb,
                                                bsl::in_place,
                                                "rhs");

                mX = MoveUtil::move(mY);

                ASSERTV(mX.error().c_str(), "rhs" == mX.error());
                ASSERT(&ta == mX.get_allocator().mechanism());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
            ASSERTV(tb.numBlocksInUse(), 0 == tb.numBlocksInUse());
        }

        if (verbose) printf("\tself-assignment\n");
        {
            bsl::unexpected<bsltf::MovableTestType> mX(bsl::in_place, 9);

            mX = MoveUtil::move(mX);

            ASSERTV(mX.error().data(), 9 == mX.error().data());
            ASSERT(bsltf::MoveState::e_NOT_MOVED == mX.error().movedFrom());
            ASSERT(bsltf::MoveState::e_NOT_MOVED == mX.error().movedInto());
        }
      } break;
      case 10: {
        // --------------------------------------------------------------------
        // BDEX STREAMING: not applicable
        //
        // Concerns:
        // 1. `bsl::unexpected` is a standard type, is not `bslx`-aware, and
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
        // COPY-ASSIGNMENT OPERATOR
        //
        // Concerns:
        // 1. Copy assignment sets the contained error of the target to that
        //    of the source and returns a reference to the target.
        // 2. The source is left unchanged.
        // 3. Assignment assigns the error; it does not destroy and rebuild
        //    it, so the target's allocator is unchanged.
        // 4. Self-assignment leaves the object unchanged.
        //
        // Plan:
        // 1. Copy-assign between `bsl::unexpected<ErrorRecord>` objects and
        //    verify the value, the returned reference, and -- through the
        //    class counters -- that exactly one copy assignment occurred.
        //    (C-1..2)
        // 2. Copy-assign between allocator-aware objects built on different
        //    test allocators and verify the target's allocator is unchanged.
        //    (C-3)
        // 3. Assign an object to itself and verify its value.  (C-4)
        //
        // Testing:
        //   unexpected& operator=(const unexpected&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY-ASSIGNMENT OPERATOR"
                            "\n========================\n");

        if (verbose) printf("\tbasic behavior\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::unexpected<ErrorRecord> X(bsl::in_place, 41);
                bsl::unexpected<ErrorRecord>       mY(bsl::in_place, 42);

                bsl::unexpected<ErrorRecord> *mR = &(mY = X);

                ASSERT(&mY == mR);
                ASSERTV(mY.error().value(), 41 == mY.error().value());
                ASSERTV(X.error().value(), 41 == X.error().value());
                ASSERTV(ErrorRecord::s_numCopyAssignments,
                        1 == ErrorRecord::s_numCopyAssignments);
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tthe target keeps its allocator\n");
        {
            bslma::TestAllocator ta("lhs", veryVeryVerbose);
            bslma::TestAllocator tb("rhs", veryVeryVerbose);
            {
                bsl::unexpected<AllocatingError> mX(bsl::allocator_arg,
                                                    &ta,
                                                    bsl::in_place,
                                                    1);
                const bsl::unexpected<AllocatingError> Y(bsl::allocator_arg,
                                                         &tb,
                                                         bsl::in_place,
                                                         2);

                mX = Y;

                ASSERTV(mX.error().value(), 2 == mX.error().value());
                ASSERT(&ta == mX.get_allocator().mechanism());
                ASSERT(&tb == Y.get_allocator().mechanism());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
            ASSERTV(tb.numBlocksInUse(), 0 == tb.numBlocksInUse());
        }

        if (verbose) printf("\tself-assignment\n");
        {
            bsl::unexpected<int>        mX(9);
            const bsl::unexpected<int>& X = mX;

            mX = X;

            ASSERTV(X.error(), 9 == X.error());
        }
      } break;
      case 8: {
        // --------------------------------------------------------------------
        // SWAP MEMBER AND FREE FUNCTIONS
        //
        // Concerns:
        // 1. The member `swap` exchanges the contained errors of the two
        //    objects.
        // 2. The free `swap` does the same, and is found by argument-
        //    dependent lookup.
        // 3. Neither allocates: `swap` exchanges the errors, so the
        //    allocators stay with their objects.
        // 4. Swapping an object with itself leaves it unchanged.
        //
        // Plan:
        // 1. Swap two `bsl::unexpected<int>` objects with the member and then
        //    with the free function, verifying the values each time.  (C-1..2)
        // 2. Swap two allocator-aware objects built on the same test
        //    allocator, wrapped in a monitor on that allocator and on the
        //    default allocator, and verify that the allocators do not move
        //    with the values.  (C-3)
        // 3. Swap an object with itself.  (C-4)
        //
        // Testing:
        //   void swap(unexpected&);
        //   void swap(unexpected&, unexpected&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nSWAP MEMBER AND FREE FUNCTIONS"
                            "\n==============================\n");

        if (verbose) printf("\tthe member `swap`\n");
        {
            bsl::unexpected<int> mX(42);
            bsl::unexpected<int> mY(99);

            mX.swap(mY);

            ASSERTV(mX.error(), 99 == mX.error());
            ASSERTV(mY.error(), 42 == mY.error());
        }

        if (verbose) printf("\tthe free `swap`\n");
        {
            bsl::unexpected<int> mX(42);
            bsl::unexpected<int> mY(99);

            swap(mX, mY);  // ADL

            ASSERTV(mX.error(), 99 == mX.error());
            ASSERTV(mY.error(), 42 == mY.error());
        }

        if (verbose) printf("\tallocator-aware, equal allocators\n");
        {
            bslma::TestAllocator ta("swap", veryVeryVerbose);
            {
                bsl::unexpected<AllocatingError> mX(bsl::allocator_arg,
                                                    &ta,
                                                    bsl::in_place,
                                                    1);
                bsl::unexpected<AllocatingError> mY(bsl::allocator_arg,
                                                    &ta,
                                                    bsl::in_place,
                                                    2);

                bslma::TestAllocatorMonitor tam(&ta);
                bslma::TestAllocatorMonitor dam(&defaultAllocator);

                swap(mX, mY);

                ASSERTV(mX.error().value(), 2 == mX.error().value());
                ASSERTV(mY.error().value(), 1 == mY.error().value());
                ASSERT(&ta == mX.get_allocator().mechanism());
                ASSERT(&ta == mY.get_allocator().mechanism());
                ASSERT(tam.isTotalSame());
                ASSERT(dam.isTotalSame());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }

        if (verbose) printf("\tself-swap\n");
        {
            bsl::unexpected<int> mX(7);

            mX.swap(mX);

            ASSERTV(mX.error(), 7 == mX.error());
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
        if (verbose) printf("\tswappability\n");
        {
            ASSERT(!std::is_swappable<bsl::unexpected<Immovable> >::value);
            ASSERT( std::is_swappable<bsl::unexpected<MoveOnly> >::value);
            ASSERT( std::is_swappable<bsl::unexpected<int> >::value);
        }
#endif
      } break;
      case 7: {
        // --------------------------------------------------------------------
        // COPY CONSTRUCTOR
        //
        // Concerns:
        // 1. The copy constructor produces an object that compares equal to
        //    the original and leaves the original unchanged.
        // 2. Exactly one copy of the contained error is made.
        // 3. The unextended copy constructor uses the currently installed
        //    default allocator, per BDE convention, *not* the allocator of
        //    the source object.
        // 4. The allocator-extended copy constructor uses the supplied
        //    allocator.
        //
        // Plan:
        // 1. Copy-construct from a `bsl::unexpected<ErrorRecord>` and verify
        //    the value, the source, and the copy-construction count.
        //    (C-1..2)
        // 2. Copy-construct from an allocator-aware object built on a test
        //    allocator and verify that the copy reports the *default*
        //    allocator.  (C-3)
        // 3. Repeat with the allocator-extended copy constructor and a second
        //    test allocator.  (C-4)
        //
        // Testing:
        //   unexpected(const unexpected&);
        //   unexpected(allocator_arg_t, allocator_type, const unexpected&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY CONSTRUCTOR"
                            "\n================\n");

        if (verbose) printf("\texactly one copy is made\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::unexpected<ErrorRecord> X(bsl::in_place, 51);
                const bsl::unexpected<ErrorRecord> Y(X);

                ASSERTV(X.error().value(), 51 == X.error().value());
                ASSERTV(Y.error().value(), 51 == Y.error().value());
                ASSERT(X == Y);
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        1 == ErrorRecord::s_numCopyConstructions);
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tthe copy uses the default allocator\n");
        {
            bslma::TestAllocator ta("source", veryVeryVerbose);
            {
                const bsl::unexpected<AllocatingError> X(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         52);
                const bsl::unexpected<AllocatingError> Y(X);

                ASSERTV(Y.error().value(), 52 == Y.error().value());
                ASSERT(&ta == X.get_allocator().mechanism());
                ASSERT(&defaultAllocator == Y.get_allocator().mechanism());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }

        if (verbose) printf("\tthe allocator-extended copy constructor\n");
        {
            bslma::TestAllocator ta("source", veryVeryVerbose);
            bslma::TestAllocator tb("target", veryVeryVerbose);
            {
                const bsl::unexpected<AllocatingError> X(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         53);
                const bsl::unexpected<AllocatingError> Y(bsl::allocator_arg,
                                                         &tb,
                                                         X);

                ASSERTV(Y.error().value(), 53 == Y.error().value());
                ASSERT(&tb == Y.get_allocator().mechanism());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
            ASSERTV(tb.numBlocksInUse(), 0 == tb.numBlocksInUse());
        }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS)
        if (verbose) printf("\tcopy and move of a move-only error\n");
        {
            // In C++20 the copy operations are offered only if the error
            // type has them, and likewise the move operations.
            typedef bsl::unexpected<MoveOnly>  MObj;
            typedef bsl::unexpected<Immovable> IObj;

            ASSERT(!std::is_copy_constructible<MObj>::value);
            ASSERT(!std::is_copy_assignable<MObj>::value);
            ASSERT( std::is_move_constructible<MObj>::value);
            ASSERT( std::is_move_assignable<MObj>::value);

            ASSERT(!std::is_copy_constructible<IObj>::value);
            ASSERT(!std::is_move_constructible<IObj>::value);
            ASSERT(!std::is_move_assignable<IObj>::value);

            ASSERT( std::is_copy_constructible<bsl::unexpected<int> >::value);
            ASSERT( std::is_copy_assignable<bsl::unexpected<int> >::value);
        }
#endif
      } break;
      case 6: {
        // --------------------------------------------------------------------
        // EQUALITY-COMPARISON OPERATORS
        //
        // Concerns:
        // 1. Two `unexpected` objects compare equal if and only if their
        //    contained errors do.
        // 2. `operator!=` is the negation of `operator==`.
        // 3. The comparison is heterogeneous: an `unexpected<E>` may be
        //    compared with an `unexpected<G>` whenever `E` and `G` are
        //    comparable.
        // 4. The operands are not modified, and the comparison works on
        //    `const` objects.
        // 5. Comparison allocates nothing.
        //
        // Plan:
        // 1. Compare `bsl::unexpected<int>` objects with equal and unequal
        //    errors with both operators.  (C-1..2, C-4)
        // 2. Compare a `bsl::unexpected<int>` with a `bsl::unexpected<long>`.
        //    (C-3)
        // 3. Compare allocator-aware objects and verify with a monitor that
        //    the default allocator is untouched.  (C-5)
        //
        // Testing:
        //   bool operator==(const unexpected&, const unexpected<G>&);
        //   bool operator!=(const unexpected&, const unexpected<G>&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nEQUALITY-COMPARISON OPERATORS"
                            "\n=============================\n");

        if (verbose) printf("\thomogeneous comparison\n");
        {
            const bsl::unexpected<int> X(42);
            const bsl::unexpected<int> Y(42);
            const bsl::unexpected<int> Z(99);

            ASSERT(X == Y);
            ASSERT(!(X != Y));
            ASSERT(!(X == Z));
            ASSERT(X != Z);
        }

        if (verbose) printf("\theterogeneous comparison\n");
        {
            const bsl::unexpected<int>  X(42);
            const bsl::unexpected<long> Y(42L);
            const bsl::unexpected<long> Z(43L);

            ASSERT(X == Y);
            ASSERT(!(X != Y));
            ASSERT(X != Z);
        }

        if (verbose) printf("\tallocator-aware error types\n");
        {
            bslma::TestAllocator ta("cmp", veryVeryVerbose);
            {
                const bsl::unexpected<AllocatingError> X(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         1);
                const bsl::unexpected<AllocatingError> Y(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         1);
                const bsl::unexpected<AllocatingError> Z(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         2);

                bslma::TestAllocatorMonitor dam(&defaultAllocator);

                ASSERT(X == Y);
                ASSERT(X != Z);

                ASSERT(dam.isTotalSame());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
      } break;
      case 5: {
        // --------------------------------------------------------------------
        // PRINT AND OUTPUT OPERATOR: not applicable
        //
        // Concerns:
        // 1. `bsl::unexpected` is a standard type; neither the standard nor
        //    this implementation gives it a `print` method or an
        //    `operator<<`.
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
        // 1. `error` returns the value the object was constructed with.
        // 2. Each of the four `error` overloads returns the reference type
        //    corresponding to the value category and constness of the object
        //    it is called on.
        // 3. The reference returned by the non-`const` lvalue overload refers
        //    to the contained error, so modifying through it is visible.
        // 4. `get_allocator` returns the allocator used by the contained
        //    error, and is available if and only if the error type is
        //    allocator-aware.
        // 5. The accessors do not allocate.
        //
        // Plan:
        // 1. Construct a `bsl::unexpected<int>` and call `error` on `const`
        //    and non-`const` lvalues, verifying the value.  (C-1)
        // 2. Use `bsl::is_same` on `decltype` to verify the declared return
        //    type of each of the four overloads.  (C-2)
        // 3. Modify the contained error through the non-`const` lvalue
        //    overload and observe the change.  (C-3)
        // 4. Construct an allocator-aware `unexpected` on a test allocator
        //    and verify `get_allocator`.  (C-4)
        // 5. Wrap the case in a `bslma::TestAllocatorMonitor` on the default
        //    allocator.  (C-5)
        //
        // Testing:
        //   const t_ERROR_TYPE&  error() const&;
        //   t_ERROR_TYPE&        error() &;
        //   const t_ERROR_TYPE&& error() const&&;
        //   t_ERROR_TYPE&&       error() &&;
        //   allocator_type get_allocator() const;
        // --------------------------------------------------------------------

        if (verbose) printf("\nBASIC ACCESSORS"
                            "\n===============\n");

        if (verbose) printf("\t`error` on lvalues\n");
        {
            bsl::unexpected<int>        mX(42);
            const bsl::unexpected<int>& X = mX;

            bslma::TestAllocatorMonitor dam(&defaultAllocator);

            ASSERTV(mX.error(), 42 == mX.error());
            ASSERTV(X.error(), 42 == X.error());

            int& ref = mX.error();
            ref      = 99;
            ASSERTV(X.error(), 99 == X.error());

            ASSERT(dam.isTotalSame());
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
        if (verbose) printf("\treturn types\n");
        {
            typedef bsl::unexpected<int> Obj;

            Obj        mX(1);
            const Obj& X = mX;

            ASSERT((bsl::is_same<decltype(mX.error()), int&>::value));
            ASSERT((bsl::is_same<decltype(X.error()), const int&>::value));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT((bsl::is_same<decltype(std::move(mX).error()),
                                 int&&>::value));
            ASSERT((bsl::is_same<decltype(std::move(X).error()),
                                 const int&&>::value));
#endif
        }
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
        if (verbose) printf("\t`error` on rvalues\n");
        {
            bsl::unexpected<bsl::string> mX(bsl::in_place, "rvalue");

            bsl::string moved = MoveUtil::move(mX).error();
            ASSERTV(moved.c_str(), "rvalue" == moved);

            const bsl::unexpected<int> X(42);
            const int&&                ref = MoveUtil::move(X).error();
            ASSERTV(ref, 42 == ref);
        }
#endif

        if (verbose) printf("\t`error` on an rvalue object, C++03 form\n");
        {
            // Without ref-qualifiers there are only the two lvalue overloads,
            // so `error()` on an rvalue object returns an lvalue reference
            // rather than an rvalue one.  *Reading* the error is spelled the
            // same either way, and is checked in every language mode: C++03
            // code that does so has to keep working when it is later compiled
            // as C++11 or newer.  Only code that names the returned reference
            // type -- as the block above does -- is mode-specific.

            ASSERTV(bsl::unexpected<int>(42).error(),
                    42 == bsl::unexpected<int>(42).error());

            const bsl::unexpected<int> X(7);
            ASSERTV(X.error(), 7 == X.error());
        }

        if (verbose) printf("\t`get_allocator`\n");
        {
            bslma::TestAllocator ta("accessor", veryVeryVerbose);
            {
                const bsl::unexpected<AllocatingError> X(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         3);

                bslma::TestAllocatorMonitor dam(&defaultAllocator);

                ASSERT(&ta == X.get_allocator().mechanism());
                ASSERT(&ta == X.error().allocator());

                ASSERT(dam.isTotalSame());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // TEST APPARATUS
        //
        // Concerns:
        // 1. `ErrorRecord` counts value constructions, copies, moves,
        //    assignments, and destructions accurately, `numAlive` reports the
        //    net count, and `isMovedFrom` reports whether the object was the
        //    source of a move.
        // 2. `AllocatingError` allocates from the allocator it is given, from
        //    the default allocator when given none, and releases what it
        //    allocated on destruction.
        //
        // Plan:
        // 1. Create, copy, move, assign, and destroy `ErrorRecord` objects in
        //    a known sequence, verifying the counters after each step.  (C-1)
        // 2. Create `AllocatingError` objects with and without an explicit
        //    allocator, verify `allocator()`, and confirm with the test
        //    allocators that all memory is returned.  (C-2)
        //
        // Testing:
        //   TEST APPARATUS
        // --------------------------------------------------------------------

        if (verbose) printf("\nTEST APPARATUS"
                            "\n==============\n");

        if (verbose) printf("\t`ErrorRecord`\n");
        {
            ErrorRecord::resetCounters();
            ASSERT(0 == ErrorRecord::numAlive());
            {
                ErrorRecord mX(3);
                ASSERTV(mX.value(), 3 == mX.value());
                ASSERT(1 == ErrorRecord::s_numConstructions);
                ASSERT(1 == ErrorRecord::numAlive());
                ASSERT(!mX.isMovedFrom());

                ErrorRecord mY(mX);
                ASSERTV(mY.value(), 3 == mY.value());
                ASSERT(1 == ErrorRecord::s_numCopyConstructions);
                ASSERT(2 == ErrorRecord::numAlive());

                mY.setValue(4);
                mX = mY;
                ASSERTV(mX.value(), 4 == mX.value());
                ASSERT(1 == ErrorRecord::s_numCopyAssignments);
                ASSERT(mX == mY);
                ASSERT(!(mX != mY));

                ErrorRecord mZ(MoveUtil::move(mY));
                ASSERTV(mZ.value(), 4 == mZ.value());
                ASSERT(1 == ErrorRecord::s_numMoveConstructions);
                ASSERT(mY.isMovedFrom());
                ASSERT(!mZ.isMovedFrom());

                mY = MoveUtil::move(mZ);
                ASSERT(1 == ErrorRecord::s_numMoveAssignments);
                ASSERT(!mY.isMovedFrom());
                ASSERT(mZ.isMovedFrom());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\t`AllocatingError`\n");
        {
            ASSERT(bslma::UsesBslmaAllocator<AllocatingError>::value);

            bslma::TestAllocator ta("apparatus", veryVeryVerbose);
            {
                AllocatingError mX(11, &ta);
                ASSERTV(mX.value(), 11 == mX.value());
                ASSERT(&ta == mX.allocator());
                ASSERTV(ta.numBlocksInUse(), 1 == ta.numBlocksInUse());

                AllocatingError mY(mX);
                ASSERTV(mY.value(), 11 == mY.value());
                ASSERT(&defaultAllocator == mY.allocator());
                ASSERT(mX == mY);

                AllocatingError mZ(12, &ta);
                mX.swap(mZ);
                ASSERTV(mX.value(), 12 == mX.value());
                ASSERTV(mZ.value(), 11 == mZ.value());
                ASSERT(mX != mZ);

                swap(mX, mZ);
                ASSERTV(mX.value(), 11 == mX.value());
                ASSERTV(mZ.value(), 12 == mZ.value());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // PRIMARY MANIPULATORS
        //
        // Concerns:
        // 1. `bsl::unexpected<E>` can be constructed from an lvalue or an
        //    rvalue of type `E`.
        // 2. It can be constructed from a value of any type `E` is
        //    constructible from, even only explicitly, and the conversion
        //    happens on the way in.
        // 3. The value constructor is `explicit`.
        // 4. The value constructor is constrained: it does not hide the copy
        //    or move constructor, and it does not accept a `bsl::in_place_t`
        //    or another `bsl::unexpected`.
        // 5. There is no default constructor -- `unexpected` has no empty
        //    state.
        // 6. The destructor releases everything the object holds.
        //
        // Plan:
        // 1. Construct `bsl::unexpected<int>` objects from an lvalue and from
        //    an rvalue `int`, and read the error back.  (C-1)
        // 2. Construct a `bsl::unexpected<long>` from an `int`, and a
        //    `bsl::unexpected<AllocatingError>` from an `int`, which
        //    `AllocatingError` accepts only explicitly.  (C-2)
        // 3. Verify with `bsl::is_convertible` that `E` does not convert
        //    implicitly to `bsl::unexpected<E>`.  (C-3)
        // 4. Copy-construct from a non-`const` lvalue `bsl::unexpected`,
        //    which the constrained value constructor would otherwise be a
        //    better match for, and verify the result.  (C-4)
        // 5. Verify with `std::is_default_constructible` that there is no
        //    default constructor.  (C-5)
        // 6. Construct `bsl::unexpected<ErrorRecord>` and
        //    `bsl::unexpected<AllocatingError>` objects, let them go out of
        //    scope, and verify with the class counters and the test
        //    allocators that nothing is left over.  (C-6)
        //
        // Testing:
        //   template <class G> explicit unexpected(G&&);
        //   ~unexpected();
        // --------------------------------------------------------------------

        if (verbose) printf("\nPRIMARY MANIPULATORS"
                            "\n====================\n");

        if (verbose) printf("\tconstruction from an error value\n");
        {
            const int            ERROR = 42;
            bsl::unexpected<int> mX(ERROR);
            ASSERTV(mX.error(), 42 == mX.error());

            bsl::unexpected<int> mY(99);
            ASSERTV(mY.error(), 99 == mY.error());
        }

        if (verbose) printf("\tconverting construction\n");
        {
            const int             ERROR = 123;
            bsl::unexpected<long> mX(ERROR);
            ASSERTV(mX.error(), 123L == mX.error());
        }

        if (verbose) printf("\tconstruction from an explicit conversion\n");
        {
            // `AllocatingError` can be built from an `int` only explicitly.
            // The value constructor direct-initializes the error, so it must
            // accept one anyway.
            ASSERT((!bsl::is_convertible<int, AllocatingError>::value));

            const bsl::unexpected<AllocatingError> X(7);
            ASSERTV(X.error().value(), 7 == X.error().value());
        }

        if (verbose) printf("\tthe value constructor is `explicit`\n");
        {
            ASSERT((!bsl::is_convertible<int,
                                         bsl::unexpected<int> >::value));
        }

        if (verbose) printf("\tthe value constructor is constrained\n");
        {
            bsl::unexpected<int> mX(3);

            // `mX` is a non-`const` lvalue, so the constrained value
            // constructor would be a better match than the copy constructor
            // if it were not constrained away.

            bsl::unexpected<int> mY(mX);
            ASSERTV(mY.error(), 3 == mY.error());
        }

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
        if (verbose) printf("\tthere is no default constructor\n");
        {
            ASSERT((!std::is_default_constructible<
                                             bsl::unexpected<int> >::value));
        }
#endif

        if (verbose) printf("\tthe destructor releases the error\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::unexpected<ErrorRecord> X((ErrorRecord(13)));
                ASSERTV(X.error().value(), 13 == X.error().value());
                ASSERT(0 < ErrorRecord::numAlive());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());

            bslma::TestAllocator ta("dtor", veryVeryVerbose);
            {
                const bsl::unexpected<AllocatingError> X(bsl::allocator_arg,
                                                         &ta,
                                                         bsl::in_place,
                                                         1234);
                ASSERTV(X.error().value(), 1234 == X.error().value());
                ASSERTV(ta.numBlocksInUse(), 0 < ta.numBlocksInUse());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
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
        // 1. Create an `unexpected`, read its error back, copy it, assign to
        //    it, swap it, and compare it.  (C-1)
        //
        // Testing:
        //   BREATHING TEST
        // --------------------------------------------------------------------

        if (verbose) printf("\nBREATHING TEST"
                            "\n==============\n");

        bsl::unexpected<int> mX(3);
        ASSERTV(mX.error(), 3 == mX.error());

        const bsl::unexpected<int> Y(mX);
        ASSERTV(Y.error(), 3 == Y.error());

        bsl::unexpected<int> mZ(0);
        mZ = Y;
        ASSERTV(mZ.error(), 3 == mZ.error());

        bsl::unexpected<int> mW(9);
        mZ.swap(mW);
        ASSERTV(mZ.error(), 9 == mZ.error());
        ASSERTV(mW.error(), 3 == mW.error());

        swap(mZ, mW);
        ASSERTV(mZ.error(), 3 == mZ.error());
        ASSERTV(mW.error(), 9 == mW.error());

        ASSERT(mZ == Y);
        ASSERT(mZ != mW);

        const bsl::unexpected<int> IP(bsl::in_place, 5);
        ASSERTV(IP.error(), 5 == IP.error());

        const bsl::unexpect_t TAG = bsl::unexpect;
        (void)TAG;
      } break;
      default: {
        fprintf(stderr, "WARNING: CASE `%d` NOT FOUND.\n", test);
        testStatus = -1;
      }
    }

    // CONCERN: no memory is ever leaked.
    ASSERTV(globalAllocator.numBlocksInUse(),
            0 == globalAllocator.numBlocksInUse());
    ASSERTV(defaultAllocator.numBlocksInUse(),
            0 == defaultAllocator.numBlocksInUse());

    // CONCERN: the global allocator is never used.
    ASSERTV(globalAllocator.numBlocksTotal(),
            0 == globalAllocator.numBlocksTotal());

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
