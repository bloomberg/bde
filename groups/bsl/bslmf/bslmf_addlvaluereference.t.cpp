// bslmf_addlvaluereference.t.cpp                                     -*-C++-*-
#include <bslmf_addlvaluereference.h>

#include <bslmf_issame.h>
#include <bslmf_typeidentity.h>

#include <bsls_bsltestutil.h>
#include <bsls_compilerfeatures.h>
#include <bsls_nullptr.h>
#include <bsls_platform.h>

#include <stdio.h>   // `printf`, `puts`
#include <stdlib.h>  // `atoi`

using namespace BloombergLP;

//=============================================================================
//                                TEST PLAN
//-----------------------------------------------------------------------------
//                                Overview
//                                --------
// The component under test defines metafunctions, `bsl::add_lvalue_reference`
// and `bsl::add_lvalue_reference_t`, which transform a template parameter
// `t_TYPE` to its corresponding lvalue reference type.  Thus, we need to
// ensure that the type produced by these metafunctions is correct for each
// possible category of types.
//
// ----------------------------------------------------------------------------
// [ 1] bsl::add_lvalue_reference::type
// [ 1] bsl::add_lvalue_reference_t
// ----------------------------------------------------------------------------
// [ 3] USAGE EXAMPLE
// [ 2] CONCERN: class template can be passed as a metafunction parameter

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

        if (0 <= testStatus && testStatus <= 100) {
            ++testStatus;
        }
    }
}

}  // close unnamed namespace

// ============================================================================
//              STANDARD BSL TEST DRIVER MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT       BSLS_BSLTESTUTIL_ASSERT
#define ASSERTV      BSLS_BSLTESTUTIL_ASSERTV

#define Q            BSLS_BSLTESTUTIL_Q   // Quote identifier literally.
#define P            BSLS_BSLTESTUTIL_P   // Print identifier and value.
#define P_           BSLS_BSLTESTUTIL_P_  // P(X) without '\n'.
#define T_           BSLS_BSLTESTUTIL_T_  // Print a tab (w/o newline).
#define L_           BSLS_BSLTESTUTIL_L_  // current Line number

//=============================================================================
//                      WARNING SUPPRESSION
//-----------------------------------------------------------------------------

// This test driver intentionally creates types with unusual use of
// cv-qualifiers in order to confirm that there are no strange corners of the
// type system that are not addressed by this traits component.  Consequently,
// we disable certain warnings from common compilers.

#if defined(BSLS_PLATFORM_CMP_MSVC)
# pragma warning(disable : 4180)
#elif defined(BSLS_PLATFORM_CMP_SUN)
# pragma error_messages(off, functypequal)
#endif

//=============================================================================
//                  GLOBAL TYPEDEFS/CONSTANTS FOR TESTING
//-----------------------------------------------------------------------------

namespace {

/// This user-defined `enum` type is used to validate
/// `bsl::add_lvalue_reference`.
enum   EnumTestType {
};

/// This user-defined `struct` type is used to validate
/// `bsl::add_lvalue_reference`.
struct StructTestType {
};

/// This user-defined `union` type is used to validate
/// `bsl::add_lvalue_reference`.
union  UnionTestType {
};

/// This user-defined base class type is used to validate
/// `bsl::add_lvalue_reference`.
class  BaseClassTestType {
};

/// This user-defined derived class type is used to validate
/// `bsl::add_lvalue_reference`.
class  DerivedClassTestType : public BaseClassTestType {
};

/// No array of this user-defined abstract class type can be formed; it is used
/// to validate `bsl::add_lvalue_reference`.
class  AbstractClassTestType {
  public:
    virtual void f() = 0;
};

/// This `struct` template fails to compile if it is instantiated, and is used
/// to validate that `bsl::add_lvalue_reference` does not instantiate its
/// (template parameter) `t_TYPE`.
template <class t_TYPE>
struct PoisonTestType {
    typedef char Instantiated[sizeof(t_TYPE) == 0 ? 1 : -1];
};

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
/// This user-defined scoped enumeration type is used to validate
/// `bsl::add_lvalue_reference`.
enum class ScopedEnumTestType {
};

/// This user-defined enumeration type, having a fixed underlying type, is used
/// to validate `bsl::add_lvalue_reference`.
enum FixedEnumTestType : short {
};

/// These opaque enumeration types, declared without enumerators, are used to
/// validate `bsl::add_lvalue_reference`.
enum class OpaqueScopedEnumTestType;
enum       OpaqueBoolEnumTestType       : bool;
enum class OpaqueScopedBoolEnumTestType : bool;
#endif  // BSLS_COMPILERFEATURES_FULL_CPP11

/// This pointer-to-member-function type is used to validate
/// `bsl::add_lvalue_reference`.
typedef int (StructTestType::*MethodPtrTestType) ();

/// This function pointer type is used to validate `bsl::add_lvalue_reference`.
typedef void (*FunctionPtrTestType) ();

/// This pointer-to-data-member type is used to validate
/// `bsl::add_lvalue_reference`.
typedef int StructTestType::* PMD;

/// This incomplete `struct` type is used to validate
/// `bsl::add_lvalue_reference`.
struct Incomplete;

/// This incomplete `union` type is used to validate
/// `bsl::add_lvalue_reference`.
union Uncomplete;

/// This `struct` template provides a `type` that is the `type` member of the
/// specified (template parameter) `t_METAFUNCTION` instantiated with the
/// specified (template parameter) `t_TYPE`.  `t_METAFUNCTION` shall be a class
/// template having a single type parameter and that provides its result as the
/// typedef-name `type`.
template <template <class> class t_METAFUNCTION, class t_TYPE>
struct ApplyMetafunction {

    // PUBLIC TYPES
    typedef typename t_METAFUNCTION<t_TYPE>::type type;
};

}  // close unnamed namespace

extern "C" {
/// This function type having C language linkage is used to validate
/// `bsl::add_lvalue_reference`.
typedef void CLinkageFunctionTestType(int);
}

                       // =============================
                       // struct AddLvalueReferenceTest
                       // =============================

/// This `struct` template provides a namespace for functions that verify the
/// result of `bsl::add_lvalue_reference`, and (in C++11 and later)
/// `bsl::add_lvalue_reference_t`, for the (template parameter) `t_TYPE` and
/// for types produced from it, reporting any failure against the specified
/// `line`.  Note that `t_TYPE` is a single type within this template, so added
/// cv-qualifiers apply to it as a whole: a pointer `t_TYPE` is itself
/// qualified, and the qualifiers are ignored for a function `t_TYPE`.
/// Also note that every result is verified for a dependent template argument.
template <class t_TYPE>
struct AddLvalueReferenceTest {

    /// Verify that the result for `t_TYPE` is the (template parameter)
    /// `t_RESULT`.
    template <class t_RESULT>
    static void testExpect(int line)
    {
        ASSERTV(line,
                (bsl::is_same<typename bsl::add_lvalue_reference<t_TYPE>::type,
                              t_RESULT>::value));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
        ASSERTV(line, (bsl::is_same<bsl::add_lvalue_reference_t<t_TYPE>,
                                    t_RESULT>::value));
#endif
    }

    /// Verify that the result for each cv-qualified form of `t_TYPE` is an
    /// lvalue reference to that form.  `t_TYPE` must not be a reference type.
    static void testCvq(int line)
    {
        typedef t_TYPE const          C;
        typedef t_TYPE       volatile V;
        typedef t_TYPE const volatile CV;

        testExpect<t_TYPE&>(line);
        AddLvalueReferenceTest<C >::template testExpect<C &>(line);
        AddLvalueReferenceTest<V >::template testExpect<V &>(line);
        AddLvalueReferenceTest<CV>::template testExpect<CV&>(line);
    }

    /// Verify that the result for each cv-qualified form of `t_TYPE` is that
    /// form, unchanged.  `t_TYPE` must be cv-`void`.
    static void testUnchanged(int line)
    {
        typedef t_TYPE const          C;
        typedef t_TYPE       volatile V;
        typedef t_TYPE const volatile CV;

        testExpect<t_TYPE>(line);
        AddLvalueReferenceTest<C >::template testExpect<C >(line);
        AddLvalueReferenceTest<V >::template testExpect<V >(line);
        AddLvalueReferenceTest<CV>::template testExpect<CV>(line);
    }

    /// Verify that the result for an lvalue reference to each cv-qualified
    /// form of `t_TYPE` is that reference type, unchanged.  `t_TYPE` must not
    /// be a reference type, nor cv-`void`.
    static void testLref(int line)
    {
        typedef t_TYPE const          C;
        typedef t_TYPE       volatile V;
        typedef t_TYPE const volatile CV;

        AddLvalueReferenceTest<t_TYPE&>::template testExpect<t_TYPE&>(line);
        AddLvalueReferenceTest<C     &>::template testExpect<C     &>(line);
        AddLvalueReferenceTest<V     &>::template testExpect<V     &>(line);
        AddLvalueReferenceTest<CV    &>::template testExpect<CV    &>(line);
    }

    /// In C++11 and later, verify that the result for an rvalue reference to
    /// each cv-qualified form of `t_TYPE` is an lvalue reference to that form;
    /// otherwise, do nothing.  `t_TYPE` must not be a reference type, nor
    /// cv-`void`.
    static void testRref(int line)
    {
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
        typedef t_TYPE const          C;
        typedef t_TYPE       volatile V;
        typedef t_TYPE const volatile CV;

        AddLvalueReferenceTest<t_TYPE&&>::template testExpect<t_TYPE&>(line);
        AddLvalueReferenceTest<C     &&>::template testExpect<C     &>(line);
        AddLvalueReferenceTest<V     &&>::template testExpect<V     &>(line);
        AddLvalueReferenceTest<CV    &&>::template testExpect<CV    &>(line);
#else
        (void)line;
#endif
    }

    /// Verify the result for each cv-qualified form of `t_TYPE`, for each
    /// cv-qualified pointer to such a form, and for lvalue and (in C++11 and
    /// later) rvalue references to any of those.  `t_TYPE` must not be a
    /// reference type, nor cv-`void`.
    static void testAll(int line)
    {
        testCvq(line);
        testLref(line);
        testRref(line);
        AddLvalueReferenceTest<t_TYPE *>::testCvq(line);
        AddLvalueReferenceTest<t_TYPE *>::testLref(line);
        AddLvalueReferenceTest<t_TYPE *>::testRref(line);
    }
};

// The following macros spell out function types from a function `SIGNATURE`
// (e.g., `int(char *, ...)`) by appending qualifiers to it.  All other testing
// uses `AddLvalueReferenceTest`.

/// Verify the result for the ordinary function type given by `SIGNATURE`, for
/// references and pointers to it, and for a pointer to member function of that
/// type.
#define TEST_ORDINARY_FUNCTION(SIGNATURE)                                     \
    {                                                                         \
        typedef bsl::type_identity<SIGNATURE>::type Function;                 \
        typedef Function StructTestType::*          MethodPtr;                \
                                                                              \
        AddLvalueReferenceTest<Function>::testAll(L_);                        \
        AddLvalueReferenceTest<MethodPtr>::testAll(L_);                       \
    }

#if defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_IN_FNC_TYPE)
/// Apply `TEST_ORDINARY_FUNCTION` to the `noexcept` form of the function
/// `SIGNATURE`.
# define TEST_NOEXCEPT_FUNCTION_FORMS(SIGNATURE)                              \
    TEST_ORDINARY_FUNCTION(SIGNATURE noexcept)
#else
# define TEST_NOEXCEPT_FUNCTION_FORMS(SIGNATURE)
#endif

/// Apply `TEST_ORDINARY_FUNCTION` to the function `SIGNATURE`.  In C++17 and
/// later, do the same for the `noexcept` form of `SIGNATURE`.
#define TEST_FUNCTION_FORMS(SIGNATURE)                                        \
    TEST_ORDINARY_FUNCTION(SIGNATURE)                                         \
    TEST_NOEXCEPT_FUNCTION_FORMS(SIGNATURE)

/// Verify that the result of `bsl::add_lvalue_reference`, and (in C++11 and
/// later) `bsl::add_lvalue_reference_t`, for the non-dependent template
/// argument `TYPE` is `RESULT`.
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
# define TEST_NON_DEPENDENT(TYPE, RESULT)                                     \
    ASSERT((bsl::is_same<bsl::add_lvalue_reference<TYPE>::type,               \
                         RESULT>::value));                                    \
    ASSERT((bsl::is_same<bsl::add_lvalue_reference_t<TYPE>,                   \
                         RESULT>::value))
#else
# define TEST_NON_DEPENDENT(TYPE, RESULT)                                     \
    ASSERT((bsl::is_same<bsl::add_lvalue_reference<TYPE>::type,               \
                         RESULT>::value))
#endif

//=============================================================================
//                              MAIN PROGRAM
//-----------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    const int                 test = argc > 1 ? atoi(argv[1]) : 0;
    const bool             verbose = argc > 2;
    const bool         veryVerbose = argc > 3;
    const bool     veryVeryVerbose = argc > 4;
    const bool veryVeryVeryVerbose = argc > 5;

    (void)veryVeryVerbose;      // suppress warning
    (void)veryVeryVeryVerbose;  // suppress warning

    setbuf(stdout, NULL);       // Use unbuffered output

    printf("TEST " __FILE__ " CASE %d\n", test);

    switch (test) { case 0:
      case 3: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE
        //
        // Concerns:
        // 1. The usage example provided in the component header file compiles,
        //    links, and runs as shown.
        //
        // Plan:
        // 1. Incorporate usage example from header into test driver, remove
        //    leading comment characters, and replace `assert` with `ASSERT`.
        //    (C-1)
        //
        // Testing:
        //   USAGE EXAMPLE
        // --------------------------------------------------------------------

        if (verbose) puts("\nUSAGE EXAMPLE"
                          "\n=============");

///Usage
///-----
// In this section we show intended use of this component.
//
///Example 1: Transforming Types to Lvalue Reference Types
///- - - - - - - - - - - - - - - - - - - - - - - - - - - -
// Suppose that we want to transform a set of types to their lvalue reference
// types.
//
// First, we instantiate the `bsl::add_lvalue_reference` template for several
// types, and use the `bsl::is_same` metafunction to assert the `type` member
// of each instantiation:
// ```
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference<int>::type,   int&>::value));
    ASSERT(false ==
          (bsl::is_same<bsl::add_lvalue_reference<int>::type,   int >::value));
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference<int&>::type,  int&>::value));
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference<int&&>::type, int&>::value));
#endif
// ```
// Finally, in C++11 and later, we instantiate the
// `bsl::add_lvalue_reference_t` alias template for the same set of types, and
// use the `bsl::is_same` metafunction to assert the resultant type of each
// instantiation:
// ```
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference_t<int>,   int&>::value));
    ASSERT(false ==
          (bsl::is_same<bsl::add_lvalue_reference_t<int>,   int >::value));
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference_t<int&>,  int&>::value));
    ASSERT(true  ==
          (bsl::is_same<bsl::add_lvalue_reference_t<int&&>, int&>::value));
#endif
// ```
// Note that use of the `bsl::add_lvalue_reference_t` alias avoids the need for
// the `::type` suffix and `typename` prefix when using the result of the
// `bsl::add_lvalue_reference` metafunction in templates.
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // CONCERN: CLASS TEMPLATE CAN BE PASSED AS A METAFUNCTION PARAMETER
        //
        // Concerns:
        // 1. `bsl::add_lvalue_reference` can be passed as the argument for a
        //    template template parameter having a single type parameter (i.e.,
        //    `template <class> class`).
        //
        // 2. The `type` member of `bsl::add_lvalue_reference` instantiated
        //    through such a template template parameter is the same as that of
        //    a direct instantiation.
        //
        // Plan:
        // 1. Instantiate `ApplyMetafunction`, which has a
        //    `template <class> class` template template parameter, with
        //    `bsl::add_lvalue_reference` and a selection of types, including
        //    non-referenceable types, and verify that its `type` member is the
        //    expected type.  (C-1..2)
        //
        // Testing:
        //   CONCERN: class template can be passed as a metafunction parameter
        // --------------------------------------------------------------------

        if (verbose) puts(
        "\nCONCERN: CLASS TEMPLATE CAN BE PASSED AS A METAFUNCTION PARAMETER"
        "\n=================================================================");

        ASSERT((bsl::is_same<ApplyMetafunction<bsl::add_lvalue_reference,
                                               int>::type,
                             int&>::value));
        ASSERT((bsl::is_same<ApplyMetafunction<bsl::add_lvalue_reference,
                                               int&>::type,
                             int&>::value));
        ASSERT((bsl::is_same<ApplyMetafunction<bsl::add_lvalue_reference,
                                               void>::type,
                             void>::value));

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
        ASSERT((bsl::is_same<ApplyMetafunction<bsl::add_lvalue_reference,
                                               int&&>::type,
                             int&>::value));
#endif
      } break;
      case 1: {
        // --------------------------------------------------------------------
        // `bsl::add_lvalue_reference::type`
        //   Ensure that the `typedef` `type` of `bsl::add_lvalue_reference`
        //   has the correct type for a variety of template parameter types.
        //
        // Concerns:
        // 1. `bsl::add_lvalue_reference` transforms each cv-qualified object
        //    type to an lvalue reference type referring to the original type.
        //
        // 2. `bsl::add_lvalue_reference` does not change the type of each
        //    cv-qualified `void` type, as there is no legal reference type to
        //    transform into.
        //
        // 3. `bsl::add_lvalue_reference` does not change an lvalue reference
        //    type.
        //
        // 4. In C++11 and later, `bsl::add_lvalue_reference` transforms an
        //    rvalue reference type to an lvalue reference type referring to
        //    the same type.
        //
        // 5. `bsl::add_lvalue_reference` does not decay arrays.
        //
        // 6. `bsl::add_lvalue_reference` produces function lvalue references
        //    from function types and function reference types.
        //
        // 7. `bsl::add_lvalue_reference_t` represents the return type of
        //    `bsl::add_lvalue_reference` metafunction for a variety of
        //    template parameter types.
        //
        // 8. `bsl::add_lvalue_reference` does not instantiate `t_TYPE`.
        //
        // 9. `bsl::add_lvalue_reference` gives the same results for a
        //    non-dependent template argument, used outside any template, as
        //    for a dependent one.
        //
        // Plan:
        // 1. Define the class template `AddLvalueReferenceTest`, whose static
        //    member functions verify results for the single (template
        //    parameter) `t_TYPE`, and for types produced from it, against a
        //    given line.  Note that every result so verified is for a template
        //    argument dependent on `t_TYPE`, which is formally the stronger
        //    test, as it also exercises types formed by substitution (e.g., a
        //    cv-qualified function type, or a reference to a reference):
        //    - `testExpect<t_RESULT>` verifies that
        //      `bsl::add_lvalue_reference<t_TYPE>` yields `t_RESULT` and, in
        //      C++11 and later, that `bsl::add_lvalue_reference_t<t_TYPE>`
        //      also yields `t_RESULT`.  (C-7)
        //    - `testCvq` applies `testExpect` to each of the four cv-qualified
        //      forms of `t_TYPE`, expecting an lvalue reference to that form.
        //      As `t_TYPE` is a single type within the template, a pointer
        //      `t_TYPE` is itself qualified, and the qualifiers are ignored
        //      for a function `t_TYPE`, so that no "abominable" function type
        //      is formed.
        //    - `testUnchanged` applies `testExpect` to each of the four
        //      cv-qualified forms of a cv-`void` `t_TYPE`, expecting that form
        //      unchanged.
        //    - `testLref` and `testRref` do the same as `testCvq` for lvalue
        //      and (in C++11 and later) rvalue references to each cv-qualified
        //      form, expecting an lvalue reference to the referenced type, and
        //      `testAll` applies `testCvq`, `testLref`, and `testRref` both to
        //      `t_TYPE` and to a pointer to `t_TYPE`.
        //
        // 2. Define the macro `TEST_FUNCTION_FORMS`, which spells out function
        //    types by appending qualifiers to a function signature (e.g.,
        //    `int(char *, ...)`), which it names via the `bsl::type_identity`
        //    class template.  Via `TEST_ORDINARY_FUNCTION`, it applies
        //    `AddLvalueReferenceTest::testAll` to the function type and to a
        //    pointer to member function of that type.  In C++17 and later, it
        //    does the same for the `noexcept` form of the signature.
        //
        // 3. Using `AddLvalueReferenceTest::testUnchanged`, verify the result
        //    for `void`.  (C-2)
        //
        // 4. Using `AddLvalueReferenceTest::testAll`, verify the result for a
        //    variety of object types, and references to them.  (C-1, 3, 4)
        //    Object types include:
        //    - fundamental, including `bool`, `char`, `double`, and
        //      `bsl::nullptr_t`
        //    - enumeration, including (C++11 and later) scoped, having a fixed
        //      underlying type, and opaque (declared without enumerators),
        //      including with a `bool` underlying type
        //    - class, including `struct`, `union`, base, derived, and abstract
        //      classes
        //    - incomplete class, including `union`
        //    - pointer to object, including pointer to cv-qualified object
        //    - pointer to function
        //    - pointer to member function
        //    - pointer to data member, and pointers to such pointers
        //
        // 5. Using `AddLvalueReferenceTest::testAll`, verify the result for
        //    arrays of known and unknown bound, of one or more dimensions,
        //    having elements of fundamental, class, pointer, and
        //    pointer-to-member type, and for pointers to such arrays.  (C-3,
        //    4, 5)
        //
        // 6. Using `TEST_FUNCTION_FORMS`, verify the results for function
        //    types returning `void`, an object, a reference, or a pointer,
        //    having zero or more parameters, with or without a C-style
        //    ellipsis, and (C++17 and later) `noexcept`, together with
        //    references and pointers to them, and pointers to member
        //    functions of those types.  Using
        //    `AddLvalueReferenceTest::testAll`, verify the result for a
        //    function type having C language linkage.  (C-1, 3, 4, 6)
        //
        // 7. Using `TEST_NON_DEPENDENT`, directly in the test case, verify the
        //    result for one non-dependent template argument of each category:
        //    cv-`void`, fundamental, enumeration, class, incomplete class,
        //    pointer, pointer to data member, pointer to member function,
        //    array of known and unknown bound, function (including, in C++17
        //    and later, a `noexcept` function), and lvalue and (C++11 and
        //    later) rvalue reference, including to a function.  (C-9)
        //
        // 8. Using `AddLvalueReferenceTest::testAll`, verify the result for a
        //    class template specialization that would fail to compile if
        //    instantiated.  (C-8)
        //
        // Testing:
        //   bsl::add_lvalue_reference::type
        //   bsl::add_lvalue_reference_t
        // --------------------------------------------------------------------

        if (verbose) puts("\n`bsl::add_lvalue_reference::type`"
                          "\n=================================");

        // C-2

        if (veryVerbose) puts("\tvoid");
        {
            AddLvalueReferenceTest<void>::testUnchanged(L_);
        }

        // C-1, 3, 4

        if (veryVerbose) puts("\tFundamental types");
        {
            AddLvalueReferenceTest<bool          >::testAll(L_);
            AddLvalueReferenceTest<char          >::testAll(L_);
            AddLvalueReferenceTest<int           >::testAll(L_);
            AddLvalueReferenceTest<double        >::testAll(L_);
            AddLvalueReferenceTest<bsl::nullptr_t>::testAll(L_);
        }

        if (veryVerbose) puts("\tEnumeration types");
        {
            AddLvalueReferenceTest<EnumTestType>::testAll(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
            AddLvalueReferenceTest<ScopedEnumTestType>::testAll(L_);
            AddLvalueReferenceTest<FixedEnumTestType >::testAll(L_);
#endif
        }

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
        if (veryVerbose) puts("\tOpaque enumeration types");
        {
            AddLvalueReferenceTest<OpaqueScopedEnumTestType    >::testAll(L_);
            AddLvalueReferenceTest<OpaqueBoolEnumTestType      >::testAll(L_);
            AddLvalueReferenceTest<OpaqueScopedBoolEnumTestType>::testAll(L_);
        }
#endif

        if (veryVerbose) puts("\tClass types");
        {
            AddLvalueReferenceTest<StructTestType       >::testAll(L_);
            AddLvalueReferenceTest<UnionTestType        >::testAll(L_);
            AddLvalueReferenceTest<BaseClassTestType    >::testAll(L_);
            AddLvalueReferenceTest<DerivedClassTestType >::testAll(L_);
            AddLvalueReferenceTest<AbstractClassTestType>::testAll(L_);
        }

        if (veryVerbose) puts("\tIncomplete class types");
        {
            AddLvalueReferenceTest<Incomplete>::testAll(L_);
            AddLvalueReferenceTest<Uncomplete>::testAll(L_);
        }

        if (veryVerbose) puts("\tPointer types");
        {
            AddLvalueReferenceTest<int                *>::testAll(L_);
            AddLvalueReferenceTest<const          int *>::testAll(L_);
            AddLvalueReferenceTest<      volatile int *>::testAll(L_);
            AddLvalueReferenceTest<const volatile int *>::testAll(L_);

            AddLvalueReferenceTest<EnumTestType         *>::testAll(L_);
            AddLvalueReferenceTest<StructTestType       *>::testAll(L_);
            AddLvalueReferenceTest<UnionTestType        *>::testAll(L_);
            AddLvalueReferenceTest<BaseClassTestType    *>::testAll(L_);
            AddLvalueReferenceTest<DerivedClassTestType *>::testAll(L_);
            AddLvalueReferenceTest<AbstractClassTestType*>::testAll(L_);
            AddLvalueReferenceTest<Incomplete           *>::testAll(L_);
            AddLvalueReferenceTest<Uncomplete           *>::testAll(L_);

            AddLvalueReferenceTest<FunctionPtrTestType  >::testAll(L_);
            AddLvalueReferenceTest<FunctionPtrTestType *>::testAll(L_);
        }

        if (veryVerbose) puts("\tPointer-to-member types");
        {
            AddLvalueReferenceTest<MethodPtrTestType    >::testAll(L_);
            AddLvalueReferenceTest<MethodPtrTestType   *>::testAll(L_);

            AddLvalueReferenceTest<PMD                        >::testAll(L_);
            AddLvalueReferenceTest<PMD                       *>::testAll(L_);
            AddLvalueReferenceTest<int StructTestType::*      >::testAll(L_);
            AddLvalueReferenceTest<int StructTestType::* *    >::testAll(L_);
            AddLvalueReferenceTest<int StructTestType::* * *  >::testAll(L_);
            AddLvalueReferenceTest<const int StructTestType::*>::testAll(L_);
            AddLvalueReferenceTest<PMD BaseClassTestType::*   >::testAll(L_);
            AddLvalueReferenceTest<PMD BaseClassTestType::* * >::testAll(L_);
        }

        // C-3, 4, 5

        if (veryVerbose) puts("\tArray types");
        {
            typedef int Array1D[5];
            typedef int Array2D[13][42];
            typedef int ArrayUnknownBound1D[];
            typedef int ArrayUnknownBound2D[][8];

            typedef int            *PtrArray1D[3];
            typedef StructTestType  ClassArray1D[2];
            typedef PMD             PMDArrayUnknownBound1D[];

            AddLvalueReferenceTest<Array1D               >::testAll(L_);
            AddLvalueReferenceTest<Array2D               >::testAll(L_);
            AddLvalueReferenceTest<ArrayUnknownBound1D   >::testAll(L_);
            AddLvalueReferenceTest<ArrayUnknownBound2D   >::testAll(L_);
            AddLvalueReferenceTest<PtrArray1D            >::testAll(L_);
            AddLvalueReferenceTest<ClassArray1D          >::testAll(L_);
            AddLvalueReferenceTest<PMDArrayUnknownBound1D>::testAll(L_);

            AddLvalueReferenceTest<Array1D            *>::testAll(L_);
            AddLvalueReferenceTest<ArrayUnknownBound1D*>::testAll(L_);
            AddLvalueReferenceTest<PtrArray1D         *>::testAll(L_);
        }

        // C-1, 3, 4, 6

        if (veryVerbose) puts("\tFunction types");
        {
            TEST_FUNCTION_FORMS(void()                          );
            TEST_FUNCTION_FORMS(int(int)                        );
            TEST_FUNCTION_FORMS(int&(int, char *, const double&));
            TEST_FUNCTION_FORMS(int(...)                        );
            TEST_FUNCTION_FORMS(const char *(const char *, ...) );

            AddLvalueReferenceTest<CLinkageFunctionTestType>::testAll(L_);
        }

        // C-9

        if (veryVerbose) puts("\tNon-dependent template arguments");
        {
            typedef void (StructTestType::*MethodPtr)();

            TEST_NON_DEPENDENT(void,                  void                 );
            TEST_NON_DEPENDENT(const volatile void,   const volatile void  );
            TEST_NON_DEPENDENT(int,                   int                 &);
            TEST_NON_DEPENDENT(EnumTestType,          EnumTestType        &);
            TEST_NON_DEPENDENT(StructTestType,        StructTestType      &);
            TEST_NON_DEPENDENT(Incomplete,            Incomplete          &);
            TEST_NON_DEPENDENT(int *,                 int                *&);
            TEST_NON_DEPENDENT(PMD,                   PMD                 &);
            TEST_NON_DEPENDENT(MethodPtr,             MethodPtr           &);
            TEST_NON_DEPENDENT(int[5],                int            (&)[5]);
            TEST_NON_DEPENDENT(int[],                 int             (&)[]);
            TEST_NON_DEPENDENT(void(),                void            (&)());
            TEST_NON_DEPENDENT(int &,                 int                 &);
            TEST_NON_DEPENDENT(void (&)(),            void            (&)());
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
            TEST_NON_DEPENDENT(int &&,                int                 &);
            TEST_NON_DEPENDENT(void (&&)(),           void            (&)());
#endif
#if defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_IN_FNC_TYPE)
            TEST_NON_DEPENDENT(int() noexcept,        int (&)() noexcept   );
#endif
        }

        // C-8

        if (veryVerbose) puts("\tClass template not to be instantiated");
        {
            AddLvalueReferenceTest<PoisonTestType<int> >::testAll(L_);
        }
      } break;
      default: {
        fprintf(stderr, "WARNING: CASE `%d' NOT FOUND.\n", test);
        testStatus = -1;
      }
    }

    if (testStatus > 0) {
        fprintf(stderr, "Error, non-zero test status = %d.\n", testStatus);
    }

    return testStatus;
}

// ----------------------------------------------------------------------------
// Copyright 2013 Bloomberg Finance L.P.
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
