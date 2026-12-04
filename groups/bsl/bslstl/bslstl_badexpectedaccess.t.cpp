// bslstl_badexpectedaccess.t.cpp                                     -*-C++-*-
#include <bslstl_badexpectedaccess.h>

#include <bslma_allocator.h>
#include <bslma_default.h>
#include <bslma_defaultallocatorguard.h>
#include <bslma_destructionutil.h>
#include <bslma_testallocator.h>
#include <bslma_testallocatormonitor.h>
#include <bslma_usesbslmaallocator.h>

#include <bslmf_assert.h>
#include <bslmf_integralconstant.h>
#include <bslmf_isconvertible.h>
#include <bslmf_isnothrowmoveconstructible.h>
#include <bslmf_issame.h>
#include <bslmf_movableref.h>
#include <bslmf_nestedtraitdeclaration.h>

#include <bsls_assert.h>
#include <bsls_bsltestutil.h>
#include <bsls_compilerfeatures.h>
#include <bsls_exceptionutil.h>
#include <bsls_libraryfeatures.h>
#include <bsls_nameof.h>
#include <bsls_objectbuffer.h>
#include <bsls_review.h>
#include <bsls_types.h>

#include <bsltf_allocargumenttype.h>
#include <bsltf_allocemplacabletesttype.h>
#include <bsltf_argumenttype.h>
#include <bsltf_convertiblevaluewrapper.h>
#include <bsltf_copymovetracker.h>
#include <bsltf_emplacabletesttype.h>
#include <bsltf_moveonlyalloctesttype.h>
#include <bsltf_nonoptionalalloctesttype.h>
#include <bsltf_stdalloctesttype.h>
#include <bsltf_stdtestallocator.h>
#include <bsltf_templatetestfacility.h>
#include <bsltf_wellbehavedmoveonlyalloctesttype.h>

#include <bslstl_string.h>  // for testing only

#include <exception>  // `std::exception`
#include <new>        // placement `new`

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
#include <type_traits>
#endif

#include <stdio.h>   // `printf`, `fflush`, `fprintf`
#include <stdlib.h>  // `atoi`
#include <string.h>  // `strcmp`

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
#include <utility>  // `std::move`
#endif

// ============================================================================
//                                 TEST PLAN
// ----------------------------------------------------------------------------
//                                  Overview
//                                  --------
// The component under test provides the exception class template
// `bsl::bad_expected_access<t_ERROR_TYPE>` and its empty base specialization
// `bsl::bad_expected_access<void>`.  Neither is a value-semantic type: an
// exception object is immutable once created (it has no manipulators, and
// assignment is suppressed), is not comparable, and is not printable, so a
// number of the canonical test cases below are "not applicable" and say so
// explicitly rather than being omitted.
//
// The salient attribute of a `bad_expected_access<t_ERROR_TYPE>` is the
// contained error, which is established by its one value constructor and
// observed by the four ref-qualified `error` accessors.  The type is therefore
// tested as a mechanism: case 2 covers the constructor and destructor, case 4
// the accessors, and cases 7 and 11 the copy and move constructors, which are
// the only other operations that establish the salient attribute.
//
// The component is available in every language mode BDE supports, so this
// driver is written in the C++03 dialect.  Two signatures differ there and the
// driver accounts for both: the move constructor takes a
// `bslmf::MovableRef<bad_expected_access>` (which *is* an rvalue reference in
// C++11 and later, so case 11 runs in every mode through
// `bslmf::MovableRefUtil::move`), and only the two lvalue `error` overloads
// exist, the rvalue-qualified pair being behind
// `BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS`.
//
// A form that C++03 forces on the caller is checked in every mode, not only in
// C++03, because such a form is a restriction and has to keep working when the
// same source is later compiled as C++11 or newer.  Case 4 therefore reads the
// error off an rvalue object in both spellings: the C++03 one everywhere, and
// the one that names the returned rvalue reference only where ref-qualifiers
// exist.  See {Pre-C++20 Differences} in `bslstl_expected.h` for the
// exceptions.
//
// The one behavior that departs from the BDE standard is allocator use: when
// `t_ERROR_TYPE` is allocator-aware, the contained error is *always*
// constructed from the global allocator, never from the default allocator and
// never from an allocator supplied by the client, so that an in-flight
// exception cannot outlive the allocator that produced its error.  Case 12 is
// dedicated to that.
//
// Global Concerns:
//  * The contained error never comes from the default allocator.
//  * No memory is leaked by any operation.
//  * ACCESSOR methods are declared `const` and `noexcept`.
// ----------------------------------------------------------------------------
// class bad_expected_access<void>
//
// CREATORS
// [ 2] bad_expected_access();
// [ 7] bad_expected_access(const bad_expected_access&);
// [ 2] ~bad_expected_access();
//
// ACCESSORS
// [ 4] const char *what() const;
// ----------------------------------------------------------------------------
// class bad_expected_access<t_ERROR_TYPE>
//
// CREATORS
// [ 2] explicit bad_expected_access(const t_ERROR_TYPE&);
// [ 2] explicit bad_expected_access(MovableRef<t_ERROR_TYPE>);
// [ 7] bad_expected_access(const bad_expected_access&);
// [11] bad_expected_access(MovableRef<bad_expected_access>);
// [ 2] ~bad_expected_access();
//
// ACCESSORS
// [ 4] const t_ERROR_TYPE&  error() const&;
// [ 4] t_ERROR_TYPE&        error() &;
// [ 4] const t_ERROR_TYPE&& error() const&&;
// [ 4] t_ERROR_TYPE&&       error() &&;
// [ 4] const t_ERROR_TYPE&  error() const;   // C++03
// [ 4] t_ERROR_TYPE&        error();         // C++03
// [ 4] const char *what() const;
// ----------------------------------------------------------------------------
// [ 1] BREATHING TEST
// [ 3] TEST APPARATUS
// [ 5] PRINT AND OUTPUT OPERATOR: not applicable
// [ 6] EQUALITY-COMPARISON OPERATORS: not applicable
// [ 8] SWAP MEMBER AND FREE FUNCTIONS: not applicable
// [ 9] COPY-ASSIGNMENT OPERATOR: not applicable (suppressed)
// [10] BDEX STREAMING: not applicable (not `bslx`-aware)
// [12] CONCERN: THE CONTAINED ERROR USES THE GLOBAL ALLOCATOR
// [13] CONCERN: EXCEPTION HIERARCHY AND THROW/CATCH
// [14] CONCERN: `noexcept` SPECIFICATIONS
// [15] CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
// [16] USAGE EXAMPLE
// [ *] CONCERN: no memory is leaked by any operation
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

typedef bslmf::MovableRefUtil MoveUtil;

// ============================================================================
//                              TEST APPARATUS
// ----------------------------------------------------------------------------

namespace {

/// The message that `what` is required to return.
const char k_WHAT[] = "Bad expected access";

                    // ====================================
                    // class BadExpectedAccessVoidTestHelper
                    // ====================================

/// A derived class that does not override `what`, so that a call on an
/// instance of it reaches `bad_expected_access<void>::what` itself.  Every
/// other test in this driver calls `what` either on a
/// `bad_expected_access<t_ERROR_TYPE>` or through a
/// `bad_expected_access<void>` reference bound to one, and
/// `bad_expected_access<t_ERROR_TYPE>` overrides `what`, so those calls never
/// reach the base class's own definition.  This class exists to reach the
/// creators of `bad_expected_access<void>`, which are `protected`, and its
/// `what`, which otherwise has no other caller.
class BadExpectedAccessVoidTestHelper : public bsl::bad_expected_access<void> {
  public:
    BadExpectedAccessVoidTestHelper() {}
};

                            // =================
                            // class ErrorRecord
                            // =================

/// A non-allocator-aware error type that counts the constructions, copies,
/// moves, and destructions it takes part in, so that the test driver can
/// verify that the exception object copies or moves exactly as often as it
/// should and does not leak.  Its move constructor takes a
/// `bslmf::MovableRef`, so it is movable in every language mode.  Case 3 tests
/// this class.  Note that only the integer `value` passed to the constructor
/// is part of the value of the object.
class ErrorRecord {

    // DATA
    int  d_value;
    bool d_movedFrom;

  public:
    // CLASS DATA
    static int s_numConstructions;
    static int s_numCopyConstructions;
    static int s_numMoveConstructions;
    static int s_numDestructions;

    // CLASS METHODS

    /// Set all of the counters maintained by this class to 0.
    static void resetCounters()
    {
        s_numConstructions     = 0;
        s_numCopyConstructions = 0;
        s_numMoveConstructions = 0;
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
    /// return a non-`const` reference to this object.
    ErrorRecord& operator=(const ErrorRecord& rhs)
    {
        d_value     = rhs.d_value;
        d_movedFrom = false;
        return *this;
    }

    // ACCESSORS

    /// Return `true` if this object has been the source of a move.
    bool isMovedFrom() const { return d_movedFrom; }

    /// Return the value of this object.
    int value() const { return d_value; }
};

int ErrorRecord::s_numConstructions     = 0;
int ErrorRecord::s_numCopyConstructions = 0;
int ErrorRecord::s_numMoveConstructions = 0;
int ErrorRecord::s_numDestructions      = 0;

                          // ======================
                          // class AllocatingError
                          // ======================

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

    // ACCESSORS

    /// Return the allocator used by this object to supply memory.
    bslma::Allocator *allocator() const { return d_allocator_p; }

    /// Return the value of this object.
    int value() const { return *d_value_p; }
};

                      // ===========================
                      // struct TestTypeCapabilities
                      // ===========================

/// This traits class reports whether the (template parameter) `TYPE`, a
/// `bsltf` test type, is copy constructible.  The primary template describes
/// a copyable type; the specializations describe the `bsltf` types that are
/// move-only.  This is spelled out rather than detected, because C++03 cannot
/// detect it; `exerciseAllOperations` checks it against the standard trait
/// wherever that exists.
template <class TYPE>
struct TestTypeCapabilities {
    typedef bsl::true_type CopyConstructible;
};

template <>
struct TestTypeCapabilities<bsltf::MoveOnlyAllocTestType> {
    typedef bsl::false_type CopyConstructible;
};

template <>
struct TestTypeCapabilities<bsltf::WellBehavedMoveOnlyAllocTestType> {
    typedef bsl::false_type CopyConstructible;
};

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

                          // ========================
                          // exerciseAllOperations<T>
                          // ========================

/// Copy construct a `bad_expected_access` from the specified `original`,
/// throw a copy, and verify that each holds the error identified by the
/// specified `id`; the specified `name` identifies the error type in any
/// failure.  The `bsl::false_type` overload does nothing, for an error type
/// that cannot be copied.  Note that throwing needs a copy constructor in
/// C++03, so the throw is exercised only here.
template <class TYPE>
void exerciseCopyAndThrow(const bsl::bad_expected_access<TYPE>& original,
                          int                                   id,
                          const char                           *name,
                          bsl::true_type)
{
    typedef bsl::bad_expected_access<TYPE> Obj;

    const Obj X(original);
    ASSERTV(name, id, testValueId(X.error()), id == testValueId(X.error()));

#ifdef BDE_BUILD_TARGET_EXC
    BSLS_TRY {
        BSLS_THROW(Obj(original));
    }
    BSLS_CATCH(const Obj& caught) {
        ASSERTV(name, id == testValueId(caught.error()));
        ASSERTV(name, 0 == strcmp(k_WHAT, caught.what()));
    }
#endif  // BDE_BUILD_TARGET_EXC
}

template <class TYPE>
void exerciseCopyAndThrow(const bsl::bad_expected_access<TYPE>&,
                          int,
                          const char *,
                          bsl::false_type)
{
}

/// Exercise every public member of `bsl::bad_expected_access<TYPE>`, and the
/// public `what` of its base `bsl::bad_expected_access<void>`, that the
/// (template parameter) `TYPE` supports, checking that each observes the
/// error it was given.  `TYPE` must be move constructible.
template <class TYPE>
void exerciseAllOperations()
{
    typedef bsl::bad_expected_access<TYPE> Obj;
    typedef TestTypeCapabilities<TYPE>     Caps;

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
    BSLMF_ASSERT(Caps::CopyConstructible::value ==
                                      std::is_copy_constructible<TYPE>::value);
#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_CONCEPTS
    // In C++20 the exception is copyable exactly when its error is.
    BSLMF_ASSERT(std::is_copy_constructible<Obj>::value ==
                                      std::is_copy_constructible<TYPE>::value);
#endif

    const char *NAME = bsls::NameOf<TYPE>().name();

    bslma::TestAllocator oa("object");

    TestValueHolder<TYPE> error(1, &oa);
    const int             ID = testValueId(error.object());

    // `explicit bad_expected_access(MovableRef<t_ERROR_TYPE>)`, moving the
    // error in so that a move-only error type works too.
    Obj        mX(MoveUtil::move(error.object()));
    const Obj& X = mX;

    // `error`, in every overload the language mode offers
    ASSERTV(NAME, ID, testValueId(mX.error()), ID == testValueId(mX.error()));
    ASSERTV(NAME, ID, testValueId(X.error()),  ID == testValueId(X.error()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
    ASSERTV(NAME, ID == testValueId(std::move(mX).error()));
    ASSERTV(NAME, ID == testValueId(std::move(X).error()));
#endif

    // `what`, on the object and through its `bad_expected_access<void>` base
    const bsl::bad_expected_access<void>& base = X;
    ASSERTV(NAME, 0 == strcmp(k_WHAT, X.what()));
    ASSERTV(NAME, 0 == strcmp(k_WHAT, base.what()));

    // the copy constructor
    exerciseCopyAndThrow(X, ID, NAME, typename Caps::CopyConstructible());

    // the move constructor
    const Obj Y(MoveUtil::move(mX));
    ASSERTV(NAME, ID, testValueId(Y.error()), ID == testValueId(Y.error()));

    // the destructor runs for `mX`, now moved-from, and for `Y`
}

                             // ================
                             // class TestDriver
                             // ================

/// This class template provides the test case bodies that are run for each
/// type in a list of test types.
template <class TYPE>
struct TestDriver {
    /// Exercise every operation of `bsl::bad_expected_access<TYPE>`.
    static void testCase15() { exerciseAllOperations<TYPE>(); }
};

}  // close unnamed namespace

// ============================================================================
//                               USAGE EXAMPLE
// ----------------------------------------------------------------------------

namespace {

///Example 1: Reporting an invalid access
///- - - - - - - - - - - - - - - - - - -
// Suppose we are writing a small type that holds either an `int` result or an
// `int` error code, and we want the accessor that returns the result to report
// the error when there is no result.  This is exactly what `bsl::expected`
// does, and -- like `bsl::expected` -- we report it by throwing a
// `bsl::bad_expected_access` carrying the error.  First, we define the type:
// ```

class IntResult {

    // DATA
    int  d_data;      // the result, or the error code
    bool d_hasValue;  // `true` if `d_data` is the result

  public:
    // CLASS METHODS

    /// Return an `IntResult` holding the specified `error` code.
    static IntResult makeError(int error)
    {
        IntResult result(error);
        result.d_hasValue = false;
        return result;
    }

    // CREATORS

    /// Create an `IntResult` holding the specified `value`.
    IntResult(int value)                                          // IMPLICIT
    : d_data(value)
    , d_hasValue(true)
    {
    }

    // ACCESSORS

    /// Return the held result.  Throw a `bsl::bad_expected_access<int>`
    /// carrying the held error code if this object holds an error.
    int value() const
    {
        if (!d_hasValue) {
            BSLS_THROW(bsl::bad_expected_access<int>(d_data));
        }
        return d_data;
    }
};

// ```
// Then, we call `value` on an object that holds an error, and catch the
// resulting exception.  Its `error` accessor reports the error that was held:
// ```

void example1()
{
    const int k_BAD_INPUT = -7;

    IntResult good(42);
    ASSERT(42 == good.value());

    IntResult bad = IntResult::makeError(k_BAD_INPUT);

#ifdef BDE_BUILD_TARGET_EXC
    BSLS_TRY {
        int value = bad.value();  // throws
        ASSERT(0 == value);       // not reached
    }
    BSLS_CATCH(const bsl::bad_expected_access<int>& e) {
        ASSERT(k_BAD_INPUT == e.error());
    }
#endif  // BDE_BUILD_TARGET_EXC

// ```
// Finally, note that code that does not care which error type was involved can
// catch the `void` specialization instead, which is a base class of every
// specialization, and report the generic message returned by `what`:
// ```

#ifdef BDE_BUILD_TARGET_EXC
    BSLS_TRY {
        int value = bad.value();  // throws
        ASSERT(0 == value);       // not reached
    }
    BSLS_CATCH(const bsl::bad_expected_access<void>& e) {
        ASSERT(0 == strcmp("Bad expected access", e.what()));
    }
#endif  // BDE_BUILD_TARGET_EXC
}

// ```

}  // close unnamed namespace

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

    // Install a test allocator as the global allocator.  Unlike most BDE test
    // drivers we cannot assert that the global allocator is never used: this
    // component deliberately constructs its contained error from it.  We
    // therefore check it only for leaks, and case 12 verifies that it is used
    // exactly where it should be.
    bslma::TestAllocator globalAllocator("global", veryVeryVerbose);
    bslma::Default::setGlobalAllocator(&globalAllocator);

    bslma::TestAllocator         defaultAllocator("default", veryVeryVerbose);
    bslma::DefaultAllocatorGuard defaultGuard(&defaultAllocator);

    switch (test) {
      case 0:  // Zero is always the leading case.
      case 16: {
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

        example1();
      } break;
      case 15: {
        // --------------------------------------------------------------------
        // CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
        //
        // Concerns:
        // 1. Every public member of `bad_expected_access<t_ERROR_TYPE>`
        //    compiles and behaves as documented for each `bsltf` test type
        //    that can be an error type, including the awkward ones: types
        //    that allocate, that are only movable, that are not assignable,
        //    that cannot be default constructed or compared, and that
        //    overload unusual operators.
        // 2. The public `what` of the `bad_expected_access<void>` base is
        //    reachable through a reference to the base.
        // 3. An operation the error type cannot support -- copying a
        //    move-only error -- is simply not offered, rather than failing to
        //    compile when the class is instantiated.
        // 4. In C++20, `std::is_copy_constructible` reports the exception
        //    copyable exactly when its error type is.
        //
        // Plan:
        // 1. For each `bsltf` test type that is move constructible, call
        //    `exerciseAllOperations`, which calls every public member the type
        //    supports and checks that each observes the error it was given.
        //    `bsltf::NonCopyConstructibleTestType` is excluded: it can be
        //    neither copied nor moved, so it cannot be passed to the value
        //    constructor at all.  The two move-only types run in every
        //    language mode, through the `MovableRef` constructor.  In C++20,
        //    `exerciseAllOperations` also compares the copy traits of the
        //    exception and of its error.  (C-1..4)
        //
        // Testing:
        //   CONCERN: EVERY OPERATION WORKS FOR EVERY `bsltf` TEST TYPE
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: EVERY OPERATION WORKS FOR EVERY"
                            " `bsltf` TEST TYPE"
                            "\n========================================"
                            "==================\n");

        RUN_EACH_TYPE(TestDriver,
                      testCase15,
                      BSLTF_TEMPLATETESTFACILITY_TEST_TYPES_USER_DEFINED);

        RUN_EACH_TYPE(TestDriver,
                      testCase15,
                      BSLTF_TEMPLATETESTFACILITY_TEST_TYPES_AWKWARD);

        RUN_EACH_TYPE(TestDriver,
                      testCase15,
                      bsltf::AllocArgumentType<1>,
                      bsltf::AllocEmplacableTestType,
                      bsltf::ArgumentType<1>,
                      bsltf::ConvertibleValueWrapper<int>,
                      bsltf::CopyMoveTracker,
                      bsltf::EmplacableTestType,
                      bsltf::NonOptionalAllocTestType,
                      bsltf::StdAllocTestType<bsl::allocator<int> >,
                      bsltf::StdAllocTestType<bsltf::StdTestAllocator<int> >);

        RUN_EACH_TYPE(TestDriver,
                      testCase15,
                      bsltf::MoveOnlyAllocTestType,
                      bsltf::WellBehavedMoveOnlyAllocTestType);
      } break;
      case 14: {
        // --------------------------------------------------------------------
        // CONCERN: `noexcept` SPECIFICATIONS
        //
        // Concerns:
        // 1. `what` is `noexcept` on both the `void` specialization and the
        //    primary template.
        // 2. All four `error` overloads are `noexcept`.
        // 3. The move constructor is `noexcept` if and only if the error type
        //    is nothrow move constructible.
        //
        // Plan:
        // 1. Apply the `noexcept` operator to each of the expressions named
        //    above and verify the result.  (C-1..2)
        // 2. Verify with `bsl::is_nothrow_move_constructible` that the move
        //    constructor of `bad_expected_access<int>` is `noexcept`.  (C-3)
        //
        // Testing:
        //   CONCERN: `noexcept` SPECIFICATIONS
        // --------------------------------------------------------------------

        if (verbose) printf("\nCONCERN: `noexcept` SPECIFICATIONS"
                            "\n==================================\n");

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT
        {
            bsl::bad_expected_access<int>        mX(42);
            const bsl::bad_expected_access<int>& X = mX;

            // `what()` is `BSLS_EXCEPTION_VIRTUAL_NOTHROW`, which, as for
            // every BDE exception type, is empty when exceptions are disabled.
#ifdef BDE_BUILD_TARGET_EXC
            ASSERT(noexcept(X.what()));
#endif
            ASSERT(noexcept(mX.error()));
            ASSERT(noexcept(X.error()));
#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS
            ASSERT(noexcept(std::move(mX).error()));
            ASSERT(noexcept(std::move(X).error()));
#endif
            const bsl::bad_expected_access<void>& B = X;
#ifdef BDE_BUILD_TARGET_EXC
            ASSERT(noexcept(B.what()));
#else
            (void)B;
#endif
        }

        {
            // The move constructor's exception specification is conditioned
            // on `bsl::is_nothrow_move_constructible`, which is `true` for a
            // scalar error type.

            ASSERT(bsl::is_nothrow_move_constructible<int>::value);
        }
#else
        if (verbose) printf("\tnot supported in this language mode\n");
#endif
      } break;
      case 13: {
        // --------------------------------------------------------------------
        // CONCERN: EXCEPTION HIERARCHY AND THROW/CATCH
        //
        // Concerns:
        // 1. `bad_expected_access<t_ERROR_TYPE>` derives from
        //    `bad_expected_access<void>`, which derives from
        //    `std::exception`.
        // 2. A thrown `bad_expected_access<t_ERROR_TYPE>` can be caught by
        //    reference to any of those three types.
        // 3. A `bad_expected_access<t_ERROR_TYPE>` caught by reference to its
        //    own type still reports the error it was thrown with, and one
        //    caught by reference to a base still reports the correct `what`.
        // 4. Throwing and catching leaks no memory.
        //
        // Plan:
        // 1. Use `bsl::is_convertible` on pointers to verify the inheritance
        //    relationships.  (C-1)
        // 2. Throw a `bad_expected_access<int>` three times, catching it once
        //    by each of the three types, and verify the payload and `what`
        //    message in each case.  (C-2..3)
        // 3. Repeat with the allocator-aware `AllocatingError` and verify
        //    that the test allocators report no outstanding blocks
        //    afterwards.  (C-4)
        //
        // Testing:
        //   CONCERN: EXCEPTION HIERARCHY AND THROW/CATCH
        // --------------------------------------------------------------------
#ifdef BDE_BUILD_TARGET_EXC

        if (verbose)
            printf("\nCONCERN: EXCEPTION HIERARCHY AND THROW/CATCH"
                   "\n===========================================\n");

        if (verbose) printf("\tinheritance relationships\n");
        {
            typedef bsl::bad_expected_access<int>  Obj;
            typedef bsl::bad_expected_access<void> Base;

            ASSERT((bsl::is_convertible<Obj *, Base *>::value));
            ASSERT((bsl::is_convertible<Base *, std::exception *>::value));
        }

        if (verbose) printf("\tcatching by each type in the hierarchy\n");
        {
            bool caught = false;
            BSLS_TRY {
                BSLS_THROW(bsl::bad_expected_access<int>(42));
            }
            BSLS_CATCH(const bsl::bad_expected_access<int>& e) {
                caught = true;
                ASSERTV(e.error(), 42 == e.error());
                ASSERT(0 == strcmp(k_WHAT, e.what()));
            }
            ASSERT(caught);

            caught = false;
            BSLS_TRY {
                BSLS_THROW(bsl::bad_expected_access<int>(42));
            }
            BSLS_CATCH(const bsl::bad_expected_access<void>& e) {
                caught = true;
                ASSERT(0 == strcmp(k_WHAT, e.what()));
            }
            ASSERT(caught);

            caught = false;
            BSLS_TRY {
                BSLS_THROW(bsl::bad_expected_access<int>(42));
            }
            BSLS_CATCH(const std::exception& e) {
                caught = true;
                ASSERT(0 == strcmp(k_WHAT, e.what()));
            }
            ASSERT(caught);
        }

        if (verbose) printf("\tan allocator-aware error leaks nothing\n");
        {
            const bsls::Types::Int64 GLOBAL_BLOCKS =
                                              globalAllocator.numBlocksInUse();
            const bsls::Types::Int64 DEFAULT_BLOCKS =
                                             defaultAllocator.numBlocksInUse();

            bool caught = false;
            BSLS_TRY {
                BSLS_THROW(
                       bsl::bad_expected_access<AllocatingError>(
                                                       AllocatingError(1234)));
            }
            BSLS_CATCH(const bsl::bad_expected_access<AllocatingError>& e) {
                caught = true;
                ASSERTV(e.error().value(), 1234 == e.error().value());
            }
            ASSERT(caught);

            ASSERTV(globalAllocator.numBlocksInUse(),
                    GLOBAL_BLOCKS == globalAllocator.numBlocksInUse());
            ASSERTV(defaultAllocator.numBlocksInUse(),
                    DEFAULT_BLOCKS == defaultAllocator.numBlocksInUse());
        }
#else   // BDE_BUILD_TARGET_EXC
        if (verbose) printf("\nCONCERN: EXCEPTION HIERARCHY AND THROW/CATCH"
                            "\nSKIPPED: exceptions are disabled\n");
#endif  // BDE_BUILD_TARGET_EXC
      } break;
      case 12: {
        // --------------------------------------------------------------------
        // CONCERN: THE CONTAINED ERROR USES THE GLOBAL ALLOCATOR
        //
        // Concerns:
        // 1. When the error type is allocator-aware, the value constructor
        //    constructs the contained error using the global allocator.
        // 2. The copy and move constructors likewise use the global
        //    allocator, and not the allocator of the source object.
        // 3. No constructor uses the default allocator, even when the
        //    source error was built from a different allocator.  The value
        //    constructors take a reference, not a value as the standard
        //    does, so no copy into a parameter touches it.
        // 4. `bad_expected_access` itself is not allocator-aware: it declares
        //    neither `allocator_type` nor the `UsesBslmaAllocator` trait, so
        //    no client can supply an allocator for it.
        //
        // Plan:
        // 1. Install distinct test allocators as the global and default
        //    allocators, construct a `bad_expected_access<AllocatingError>`
        //    from an error built on a third allocator, and verify with
        //    `allocator()` that the contained error uses the global one.
        //    (C-1, C-3)
        // 2. Copy and move the exception object and repeat the check.  (C-2)
        // 3. Use a `bslma::TestAllocatorMonitor` on the default allocator
        //    across every construction, from an lvalue and an rvalue error
        //    and from another exception, to confirm they leave it
        //    untouched.  (C-3)
        // 4. Verify that `bslma::UsesBslmaAllocator` is `false` for
        //    `bad_expected_access<AllocatingError>`.  (C-4)
        //
        // Testing:
        //   CONCERN: THE CONTAINED ERROR USES THE GLOBAL ALLOCATOR
        // --------------------------------------------------------------------

        if (verbose)
            printf("\nCONCERN: THE CONTAINED ERROR USES THE GLOBAL ALLOCATOR"
                   "\n======================================================"
                   "\n");

        typedef bsl::bad_expected_access<AllocatingError> Obj;

        if (verbose) printf("\tthe exception type is not allocator-aware\n");
        {
            ASSERT(!bslma::UsesBslmaAllocator<Obj>::value);
            ASSERT(!bslma::UsesBslmaAllocator<
                                      bsl::bad_expected_access<int> >::value);
        }

        if (verbose) printf("\tevery constructor uses the global allocator\n");
        {
            bslma::TestAllocator ta("supplied", veryVeryVerbose);

            {
                const AllocatingError ERROR(77, &ta);
                ASSERT(&ta == ERROR.allocator());

                AllocatingError mE(77, &ta);

                bslma::TestAllocatorMonitor dam(&defaultAllocator);

                const Obj X(ERROR);
                ASSERTV(X.error().value(), 77 == X.error().value());
                ASSERTV(&globalAllocator == X.error().allocator());

                Obj mY(MoveUtil::move(mE));
                ASSERTV(mY.error().value(), 77 == mY.error().value());
                ASSERTV(&globalAllocator == mY.error().allocator());

                const Obj COPY(X);
                ASSERTV(COPY.error().value(), 77 == COPY.error().value());
                ASSERTV(&globalAllocator == COPY.error().allocator());

                const Obj MOVED(MoveUtil::move(mY));
                ASSERTV(MOVED.error().value(), 77 == MOVED.error().value());
                ASSERTV(&globalAllocator == MOVED.error().allocator());

                ASSERT(dam.isTotalSame());
            }

            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
      } break;
      case 11: {
        // --------------------------------------------------------------------
        // MOVE CONSTRUCTOR
        //
        // Concerns:
        // 1. The move constructor produces an object whose contained error
        //    has the value of the original.
        // 2. The move constructor moves, rather than copies, the contained
        //    error when the error type supports it.
        // 3. The moved-from object remains destructible.
        // 4. The move constructor is available in every language mode: it
        //    takes a `bslmf::MovableRef`, which *is* an rvalue reference in
        //    C++11 and later.
        // 5. The moved error keeps the original's allocator, even if the
        //    global allocator has changed since, so a move that is `noexcept`
        //    never allocates.
        //
        // Plan:
        // 1. Move-construct, through `bslmf::MovableRefUtil::move`, from a
        //    `bad_expected_access<bsl::string>` holding a string long enough
        //    that a copy would allocate, and verify both the resulting value
        //    and that the global allocator supplied no new block.  (C-1..2,
        //    C-4)
        // 2. Let the moved-from object go out of scope and verify with the
        //    `ErrorRecord` counters that nothing is left over.  (C-3)
        // 3. Make an object under one global allocator, install another,
        //    move-construct, and verify that the second allocator supplied
        //    nothing and the moved error uses the first.  (C-5)
        //
        // Testing:
        //   bad_expected_access(MovableRef<bad_expected_access>);
        // --------------------------------------------------------------------

        if (verbose) printf("\nMOVE CONSTRUCTOR"
                            "\n================\n");

        {
            const char k_LONG[] = "a string too long for any short-string "
                                  "optimization to hold in place";

            bsl::bad_expected_access<bsl::string> mX((bsl::string(k_LONG)));

            const bsls::Types::Int64 BLOCKS =
                                              globalAllocator.numBlocksTotal();

            const bsl::bad_expected_access<bsl::string> Y(
                                                        MoveUtil::move(mX));

            ASSERTV(Y.error().c_str(), k_LONG == Y.error());

            // Moving allocated nothing new from the global allocator.

            ASSERTV(globalAllocator.numBlocksTotal(),
                    BLOCKS == globalAllocator.numBlocksTotal());
        }

        {
            ErrorRecord::resetCounters();
            {
                bsl::bad_expected_access<ErrorRecord> mX((ErrorRecord(5)));
                const bsl::bad_expected_access<ErrorRecord> Y(
                                                        MoveUtil::move(mX));
                ASSERTV(Y.error().value(), 5 == Y.error().value());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        {
            // C-5
            const char k_LONG[] = "a string too long for any short-string "
                                  "optimization to hold in place";

            bslma::TestAllocator laterGlobal("later global", veryVeryVerbose);

            bsl::bad_expected_access<bsl::string> mX((bsl::string(k_LONG)));

            bslma::Default::setGlobalAllocator(&laterGlobal);
            {
                const bsl::bad_expected_access<bsl::string> Y(
                                                        MoveUtil::move(mX));

                ASSERTV(Y.error().c_str(), k_LONG == Y.error());
                ASSERTV(laterGlobal.numBlocksTotal(),
                        0 == laterGlobal.numBlocksTotal());
                ASSERT(&globalAllocator ==
                                       Y.error().get_allocator().mechanism());
            }
            bslma::Default::setGlobalAllocator(&globalAllocator);
        }
      } break;
      case 10: {
        // --------------------------------------------------------------------
        // BDEX STREAMING: not applicable
        //
        // Concerns:
        // 1. `bad_expected_access` is an exception type, is not `bslx`-aware,
        //    and provides no externalization support.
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
        // COPY-ASSIGNMENT OPERATOR: not applicable
        //
        // Concerns:
        // 1. Copy assignment of `bad_expected_access<t_ERROR_TYPE>` is
        //    suppressed: the class declares a move constructor, so the
        //    compiler does not generate either assignment operator.
        //
        // Plan:
        // 1. Verify with `std::is_copy_assignable` and
        //    `std::is_move_assignable` that neither assignment operator is
        //    available.  (C-1)
        //
        // Testing:
        //   COPY-ASSIGNMENT OPERATOR: not applicable
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY-ASSIGNMENT OPERATOR: not applicable"
                            "\n========================================\n");

#ifdef BSLS_LIBRARYFEATURES_HAS_CPP11_BASELINE_LIBRARY
        ASSERT((
             !std::is_copy_assignable<bsl::bad_expected_access<int> >::value));
        ASSERT((
             !std::is_move_assignable<bsl::bad_expected_access<int> >::value));
        ASSERT((!std::is_copy_assignable<
                            bsl::bad_expected_access<bsl::string> >::value));
        ASSERT((!std::is_move_assignable<
                            bsl::bad_expected_access<bsl::string> >::value));
#else
        if (verbose) printf("\tno traits to check in this language mode\n");
#endif
      } break;
      case 8: {
        // --------------------------------------------------------------------
        // SWAP MEMBER AND FREE FUNCTIONS: not applicable
        //
        // Concerns:
        // 1. `bad_expected_access` provides no `swap`, and the standard does
        //    not require one.
        //
        // Plan:
        // 1. There is nothing to test.  (C-1)
        //
        // Testing:
        //   SWAP MEMBER AND FREE FUNCTIONS: not applicable
        // --------------------------------------------------------------------

        if (verbose) printf("\nSWAP MEMBER AND FREE FUNCTIONS: not applicable"
                            "\n=============================================="
                            "\n");
      } break;
      case 7: {
        // --------------------------------------------------------------------
        // COPY CONSTRUCTOR
        //
        // Concerns:
        // 1. The copy constructor produces an object whose contained error
        //    compares equal to that of the original.
        // 2. The original is left unchanged.
        // 3. The copy constructor is available on the `void` specialization
        //    (which every derived exception object needs in order to be
        //    thrown) and produces an object whose `what` is unchanged.
        // 4. Exactly one copy of the error is made.
        //
        // Plan:
        // 1. Copy-construct from a `bad_expected_access<int>` and verify both
        //    objects.  (C-1..2)
        // 2. Copy-construct a `bad_expected_access<ErrorRecord>` and verify
        //    the copy-construction count.  (C-4)
        // 3. Copy-construct a derived object -- the only way to reach the
        //    `protected` copy constructor of `bad_expected_access<void>` --
        //    bind a base reference to the copy, and check `what`.  (C-3)
        //
        // Testing:
        //   bad_expected_access(const bad_expected_access&);
        // --------------------------------------------------------------------

        if (verbose) printf("\nCOPY CONSTRUCTOR"
                            "\n================\n");

        if (verbose) printf("\tthe primary template\n");
        {
            const bsl::bad_expected_access<int> X(99);
            const bsl::bad_expected_access<int> Y(X);

            ASSERTV(X.error(), 99 == X.error());
            ASSERTV(Y.error(), 99 == Y.error());
            ASSERT(0 == strcmp(k_WHAT, Y.what()));
        }

        if (verbose) printf("\texactly one copy of the error is made\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::bad_expected_access<ErrorRecord> X(
                                                             (ErrorRecord(7)));
                const int COPIES = ErrorRecord::s_numCopyConstructions;

                const bsl::bad_expected_access<ErrorRecord> Y(X);

                ASSERTV(Y.error().value(), 7 == Y.error().value());
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        COPIES + 1 == ErrorRecord::s_numCopyConstructions);
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tthe `void` specialization\n");
        {
            // The creators of `bad_expected_access<void>` are `protected`, so
            // its copy constructor can only be reached through a derived
            // object -- which is what a `throw` expression does.

            const bsl::bad_expected_access<int>   D(1);
            const bsl::bad_expected_access<int>   COPY(D);
            const bsl::bad_expected_access<void>& B = COPY;

            ASSERT(0 == strcmp(k_WHAT, B.what()));
        }
      } break;
      case 6: {
        // --------------------------------------------------------------------
        // EQUALITY-COMPARISON OPERATORS: not applicable
        //
        // Concerns:
        // 1. `bad_expected_access` is an exception type, not a value-semantic
        //    type, and neither the standard nor this implementation gives it
        //    comparison operators.
        //
        // Plan:
        // 1. There is nothing to test.  (C-1)
        //
        // Testing:
        //   EQUALITY-COMPARISON OPERATORS: not applicable
        // --------------------------------------------------------------------

        if (verbose) printf("\nEQUALITY-COMPARISON OPERATORS: not applicable"
                            "\n============================================="
                            "\n");
      } break;
      case 5: {
        // --------------------------------------------------------------------
        // PRINT AND OUTPUT OPERATOR: not applicable
        //
        // Concerns:
        // 1. `bad_expected_access` provides no `print` method and no
        //    `operator<<`; the `what` accessor, tested in case 4, is the only
        //    textual representation it offers.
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
        // 4. `what` returns "Bad expected access" on both the primary
        //    template and the `void` specialization.
        // 5. The accessors do not allocate.
        //
        // Plan:
        // 1. Construct a `bad_expected_access<int>` and call `error` on
        //    `const` and non-`const` lvalues, verifying the value.  (C-1)
        // 2. Use `bsl::is_same` on `decltype` to verify the declared return
        //    type of each overload.  (C-2)
        // 3. Modify the contained error through the reference returned by the
        //    non-`const` lvalue overload and observe the change.  (C-3)
        // 4. Call `what` on a `bad_expected_access<int>`, on a reference to
        //    its `bad_expected_access<void>` base, and on a standalone
        //    `bad_expected_access<void>` obtained by catching one.  Call it
        //    also on a derived class that does not override it, to reach
        //    the base class's own definition.  (C-4)
        // 5. Wrap the case in a `bslma::TestAllocatorMonitor` on the default
        //    allocator.  (C-5)
        //
        // Testing:
        //   const t_ERROR_TYPE&  error() const&;
        //   t_ERROR_TYPE&        error() &;
        //   const t_ERROR_TYPE&& error() const&&;
        //   t_ERROR_TYPE&&       error() &&;
        //   const char *what() const;
        // --------------------------------------------------------------------

        if (verbose) printf("\nBASIC ACCESSORS"
                            "\n===============\n");

        bslma::TestAllocatorMonitor dam(&defaultAllocator);

        if (verbose) printf("\t`error` on lvalues\n");
        {
            bsl::bad_expected_access<int>        mX(42);
            const bsl::bad_expected_access<int>& X = mX;

            ASSERTV(mX.error(), 42 == mX.error());
            ASSERTV(X.error(), 42 == X.error());

            int& ref = mX.error();
            ref      = 99;
            ASSERTV(X.error(), 99 == X.error());
        }

#ifdef BSLS_COMPILERFEATURES_SUPPORT_DECLTYPE
        if (verbose) printf("\treturn types\n");
        {
            typedef bsl::bad_expected_access<int> Obj;

            Obj        mX(1);
            const Obj& X = mX;
            (void)mX;
            (void)X;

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
            bsl::bad_expected_access<bsl::string> mX(
                                                  (bsl::string("rvalue")));
            bsl::string moved = std::move(mX).error();
            ASSERTV(moved.c_str(), "rvalue" == moved);

            const bsl::bad_expected_access<int> X(42);
            const int&&                         ref = std::move(X).error();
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

            const bsl::bad_expected_access<int> X(42);
            ASSERTV(X.error(), 42 == X.error());
            ASSERTV(bsl::bad_expected_access<int>(42).error(),
                    42 == bsl::bad_expected_access<int>(42).error());
        }

        if (verbose) printf("\t`what`\n");
        {
            const bsl::bad_expected_access<int>   X(42);
            const bsl::bad_expected_access<void>& B = X;

            ASSERTV(X.what(), 0 == strcmp(k_WHAT, X.what()));
            ASSERTV(B.what(), 0 == strcmp(k_WHAT, B.what()));

            // `B` above is a `bad_expected_access<void>` reference bound to
            // a `bad_expected_access<int>`, so `B.what()` dispatches to the
            // derived override, not the base's own `what`.  Reach that with
            // a helper that does not override it.
            const BadExpectedAccessVoidTestHelper H;
            ASSERTV(H.what(), 0 == strcmp(k_WHAT, H.what()));
        }

        ASSERT(dam.isTotalSame());
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // TEST APPARATUS
        //
        // Concerns:
        // 1. `ErrorRecord` counts value constructions, copy constructions,
        //    move constructions, and destructions accurately, and `numAlive`
        //    reports the net count.
        // 2. `ErrorRecord` is movable in every language mode -- its move
        //    constructor takes a `bslmf::MovableRef` -- and `isMovedFrom`
        //    reports whether an object was the source of a move.
        // 3. `AllocatingError` allocates from the allocator it is given, from
        //    the default allocator when given none, and releases what it
        //    allocated on destruction.
        //
        // Plan:
        // 1. Create, copy, move, and destroy `ErrorRecord` objects in a known
        //    sequence and verify the counters after each step.  (C-1..2)
        // 2. Create `AllocatingError` objects with and without an explicit
        //    allocator, verify `allocator()`, and confirm with the test
        //    allocators that all memory is returned.  (C-3)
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
                ASSERT(0 == ErrorRecord::s_numCopyConstructions);
                ASSERT(0 == ErrorRecord::s_numMoveConstructions);
                ASSERT(1 == ErrorRecord::numAlive());

                ErrorRecord mY(mX);
                ASSERTV(mY.value(), 3 == mY.value());
                ASSERT(1 == ErrorRecord::s_numCopyConstructions);
                ASSERT(2 == ErrorRecord::numAlive());
                ASSERT(!mX.isMovedFrom());

                ErrorRecord mZ(MoveUtil::move(mY));
                ASSERTV(mZ.value(), 3 == mZ.value());
                ASSERT(1 == ErrorRecord::s_numMoveConstructions);
                ASSERT(3 == ErrorRecord::numAlive());
                ASSERT(mY.isMovedFrom());
                ASSERT(!mZ.isMovedFrom());
            }
            ASSERT(3 == ErrorRecord::s_numDestructions);
            ASSERT(0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\t`AllocatingError`\n");
        {
            ASSERT(bslma::UsesBslmaAllocator<AllocatingError>::value);

            bslma::TestAllocator ta("apparatus", veryVeryVerbose);
            {
                const AllocatingError X(11, &ta);
                ASSERTV(X.value(), 11 == X.value());
                ASSERT(&ta == X.allocator());
                ASSERTV(ta.numBlocksInUse(), 1 == ta.numBlocksInUse());

                const AllocatingError Y(X);
                ASSERTV(Y.value(), 11 == Y.value());
                ASSERT(&defaultAllocator == Y.allocator());

                const AllocatingError Z(X, &ta);
                ASSERTV(Z.value(), 11 == Z.value());
                ASSERT(&ta == Z.allocator());
            }
            ASSERTV(ta.numBlocksInUse(), 0 == ta.numBlocksInUse());
        }
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // PRIMARY MANIPULATORS
        //
        // Concerns:
        // 1. `bad_expected_access<t_ERROR_TYPE>` can be constructed from a
        //    value of type `t_ERROR_TYPE`, and the resulting object holds
        //    that value.
        // 2. The value constructor is `explicit`.
        // 3. The destructor releases everything the object holds.
        // 4. `bad_expected_access<void>` can be created and destroyed (by a
        //    derived class; its creators are `protected`).
        // 5. The error type need not be copy-assignable or default
        //    constructible.
        // 6. An lvalue error is copied once and not moved from; an rvalue
        //    error is moved once and not copied.
        //
        // Plan:
        // 1. Construct `bad_expected_access<int>`,
        //    `bad_expected_access<bsl::string>`, and
        //    `bad_expected_access<ErrorRecord>` objects and verify the
        //    contained error through `error`.  (C-1, C-5)
        // 2. Verify with `bsl::is_convertible` that `t_ERROR_TYPE` does not
        //    convert implicitly to the exception type.  (C-2)
        // 3. Let each object go out of scope and verify with the
        //    `ErrorRecord` counters and the test allocators that nothing is
        //    left over.  (C-3)
        // 4. Construct a derived object, which creates and destroys its
        //    `bad_expected_access<void>` base.  (C-4)
        // 5. Construct a `bad_expected_access<ErrorRecord>` from a named
        //    lvalue and verify that exactly one copy and no move took place.
        //    Construct one from a moved lvalue and verify that exactly one
        //    move and no copy took place, and that the source was moved
        //    from.  (C-6)
        //
        // Testing:
        //   bad_expected_access();
        //   explicit bad_expected_access(const t_ERROR_TYPE&);
        //   explicit bad_expected_access(MovableRef<t_ERROR_TYPE>);
        //   ~bad_expected_access();
        // --------------------------------------------------------------------

        if (verbose) printf("\nPRIMARY MANIPULATORS"
                            "\n====================\n");

        if (verbose) printf("\tconstruction from an error value\n");
        {
            const bsl::bad_expected_access<int> X(42);
            ASSERTV(X.error(), 42 == X.error());

            const bsl::bad_expected_access<bsl::string> Y(
                                                     (bsl::string("oops")));
            ASSERTV(Y.error().c_str(), "oops" == Y.error());
        }

        if (verbose) printf("\tthe value constructor is `explicit`\n");
        {
            ASSERT((!bsl::is_convertible<int,
                                    bsl::bad_expected_access<int> >::value));
        }

        if (verbose) printf("\tan lvalue error is copied once\n");
        {
            ErrorRecord::resetCounters();
            {
                ErrorRecord mE(13);

                const bsl::bad_expected_access<ErrorRecord> X(mE);

                ASSERTV(X.error().value(), 13 == X.error().value());

                ASSERTV(ErrorRecord::s_numConstructions,
                        1 == ErrorRecord::s_numConstructions);
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        1 == ErrorRecord::s_numCopyConstructions);
                ASSERTV(ErrorRecord::s_numMoveConstructions,
                        0 == ErrorRecord::s_numMoveConstructions);

                ASSERT(!mE.isMovedFrom());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tan rvalue error is moved once\n");
        {
            ErrorRecord::resetCounters();
            {
                ErrorRecord mE(14);

                const bsl::bad_expected_access<ErrorRecord> X(
                                                         MoveUtil::move(mE));

                ASSERTV(X.error().value(), 14 == X.error().value());

                ASSERTV(ErrorRecord::s_numConstructions,
                        1 == ErrorRecord::s_numConstructions);
                ASSERTV(ErrorRecord::s_numCopyConstructions,
                        0 == ErrorRecord::s_numCopyConstructions);
                ASSERTV(ErrorRecord::s_numMoveConstructions,
                        1 == ErrorRecord::s_numMoveConstructions);

                ASSERT(mE.isMovedFrom());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());
        }

        if (verbose) printf("\tthe destructor releases the error\n");
        {
            ErrorRecord::resetCounters();
            {
                const bsl::bad_expected_access<ErrorRecord> X(
                                                            (ErrorRecord(13)));
                ASSERTV(X.error().value(), 13 == X.error().value());
                ASSERT(0 < ErrorRecord::numAlive());
            }
            ASSERTV(ErrorRecord::numAlive(), 0 == ErrorRecord::numAlive());

            const bsls::Types::Int64 BLOCKS =
                                              globalAllocator.numBlocksInUse();
            {
                const bsl::bad_expected_access<AllocatingError> X(
                                                       AllocatingError(1234));
                ASSERTV(X.error().value(), 1234 == X.error().value());
            }
            ASSERTV(globalAllocator.numBlocksInUse(),
                    BLOCKS == globalAllocator.numBlocksInUse());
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
        // 1. Create an exception object, read its error and message back, and
        //    throw and catch it.  (C-1)
        //
        // Testing:
        //   BREATHING TEST
        // --------------------------------------------------------------------

        if (verbose) printf("\nBREATHING TEST"
                            "\n==============\n");

        const bsl::bad_expected_access<int> X(42);
        ASSERTV(X.error(), 42 == X.error());
        ASSERTV(X.what(), 0 == strcmp(k_WHAT, X.what()));

#ifdef BDE_BUILD_TARGET_EXC
        bool caught = false;
        BSLS_TRY {
            BSLS_THROW(bsl::bad_expected_access<int>(7));
        }
        BSLS_CATCH(const bsl::bad_expected_access<void>& e) {
            caught = true;
            ASSERTV(e.what(), 0 == strcmp(k_WHAT, e.what()));
        }
        ASSERT(caught);
#endif  // BDE_BUILD_TARGET_EXC
      } break;
      default: {
        fprintf(stderr, "WARNING: CASE `%d` NOT FOUND.\n", test);
        testStatus = -1;
      }
    }

    // CONCERN: no memory is ever leaked.  Note that the default allocator is
    // checked only for leaks: the *arguments* to the value constructor -- the
    // `bsl::string` and `AllocatingError` temporaries the cases above build --
    // legitimately come from it.  What must not touch it is the exception
    // object's own copy of the error, which case 12 verifies directly.
    ASSERTV(globalAllocator.numBlocksInUse(),
            0 == globalAllocator.numBlocksInUse());
    ASSERTV(defaultAllocator.numBlocksInUse(),
            0 == defaultAllocator.numBlocksInUse());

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
