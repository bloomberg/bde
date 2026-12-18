// bslmf_memberfunctionpointertraits.t.cpp                            -*-C++-*-

#include <bslmf_memberfunctionpointertraits.h>

#include <bslmf_addconst.h>
#include <bslmf_addcv.h>
#include <bslmf_addvolatile.h>
#include <bslmf_integralconstant.h>
#include <bslmf_issame.h>
#include <bslmf_typelist.h>
#include <bslmf_voidtype.h>

#include <bsls_bsltestutil.h>
#include <bsls_compilerfeatures.h>
#include <bsls_nullptr.h>

#include <stdio.h>           // printf
#include <stdlib.h>          // atoi

using namespace BloombergLP;

//=============================================================================
//                             TEST PLAN
//-----------------------------------------------------------------------------
//                              Overview
//                              --------
//  This test driver verifies the traits reported by
//  `bslmf::MemberFunctionPointerTraits`, and the result of
//  `bslmf::IsMemberFunctionPointer`, for pointers to member functions of every
//  supported cv-qualification, ref-qualification, and `noexcept`-ness, and for
//  types that are not member function pointers.
//
//  To ensure full coverage while testing each member, the test cases
//  incrementally add complexity to the member function type under test.  A
//  member is listed against the first test case whose member function types
//  can cover its range, but it is not truly tested until all the more complex
//  member function types are tested in the final test case before the usage
//  example.  Testing leads with the null case, for types that are not member
//  function pointers, so that the later tests are completing coverage rather
//  than reporting an even more incomplete test.
//-----------------------------------------------------------------------------
// PUBLIC CLASS DATA
// [ 3] bslmf::IsMemberFunctionPointer
// [ 9] bslmf::MemberFunctionPointerTraits::IS_LVALREF_QUALIFIED
// [ 4] bslmf::MemberFunctionPointerTraits::IS_MEMBER_FUNCTION_PTR
// [ 5] bslmf::MemberFunctionPointerTraits::IS_NOEXCEPT
// [ 9] bslmf::MemberFunctionPointerTraits::IS_RVALREF_QUALIFIED
//
// PUBLIC TYPES
// [ 5] bslmf::MemberFunctionPointerTraits::ArgumentList
// [ 5] bslmf::MemberFunctionPointerTraits::ClassType
// [ 5] bslmf::MemberFunctionPointerTraits::ResultType
//-----------------------------------------------------------------------------
// [10] USAGE EXAMPLE
// [ 1] BREATHING TEST
// [ 2] TEST MACHINERY
// [ 4] CONCERN: unsupported-type instantiations are empty
// [ 5] CONCERN: pointer to non-cv-qualified member function
// [ 6] CONCERN: pointer to `const` member function
// [ 7] CONCERN: pointer to `volatile` member function
// [ 8] CONCERN: pointer to `const volatile` member function
// [ 9] CONCERN: pointer to ref-qualified member function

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
//               STANDARD BSL TEST DRIVER MACRO ABBREVIATIONS
// ----------------------------------------------------------------------------

#define ASSERT       BSLS_BSLTESTUTIL_ASSERT
#define ASSERTV      BSLS_BSLTESTUTIL_ASSERTV

#define LOOP_ASSERT  BSLS_BSLTESTUTIL_LOOP_ASSERT
#define LOOP0_ASSERT BSLS_BSLTESTUTIL_LOOP0_ASSERT
#define LOOP1_ASSERT BSLS_BSLTESTUTIL_LOOP1_ASSERT
#define LOOP2_ASSERT BSLS_BSLTESTUTIL_LOOP2_ASSERT
#define LOOP3_ASSERT BSLS_BSLTESTUTIL_LOOP3_ASSERT
#define LOOP4_ASSERT BSLS_BSLTESTUTIL_LOOP4_ASSERT
#define LOOP5_ASSERT BSLS_BSLTESTUTIL_LOOP5_ASSERT
#define LOOP6_ASSERT BSLS_BSLTESTUTIL_LOOP6_ASSERT

#define Q            BSLS_BSLTESTUTIL_Q   // Quote identifier literally.
#define P            BSLS_BSLTESTUTIL_P   // Print identifier and value.
#define P_           BSLS_BSLTESTUTIL_P_  // P(X) without '\n'.
#define T_           BSLS_BSLTESTUTIL_T_  // Print a tab (w/o newline).
#define L_           BSLS_BSLTESTUTIL_L_  // current Line number

//=============================================================================
//                  GLOBAL TYPEDEFS/CONSTANTS FOR TESTING
//-----------------------------------------------------------------------------

#define ASSERT_SAME(T1,T2) ASSERT((1 == bsl::is_same<T1,T2>::value))

// The following classes are used as parameter, result, and class types of the
// pointer-to-member-function types under test.  An exception specification
// may not appear in a `typedef` before C++17, so in C++11 and later each class
// also declares `noexcept` member functions, from which the `noexcept`
// pointer-to-member-function types below are obtained using `decltype`.
// Before C++17, `noexcept` is not part of the type, so those types are the
// same as the corresponding types without `noexcept`.

struct T0 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T0 memFnNE() noexcept;
    T0 memFnCNE() const noexcept;
    T0 memFnVNE() volatile noexcept;
    T0 memFnCVNE() const volatile noexcept;
    T0 memFnRNE() && noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T1 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T1 memFnNE(T1) noexcept;
    T1 memFnCNE(T1) const noexcept;
    T1 memFnVNE(T1) volatile noexcept;
    T1 memFnCVNE(T1) const volatile noexcept;
    T1 memFnCRNE(T1) const && noexcept;
    T1 ellipsisNE(T1, ...) noexcept;
    T1 ellipsisCVNE(T1, ...) const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T2 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T2 memFnNE(T1, T2) noexcept;
    T2 memFnCNE(T1, T2) const noexcept;
    T2 memFnVNE(T1, T2) volatile noexcept;
    T2 memFnCVNE(T1, T2) const volatile noexcept;
    T2 memFnVRNE(T1, T2) volatile && noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T3 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T3 memFnNE(T1, T2, T3) noexcept;
    T3 memFnCNE(T1, T2, T3) const noexcept;
    T3 memFnVNE(T1, T2, T3) volatile noexcept;
    T3 memFnCVNE(T1, T2, T3) const volatile noexcept;
    T3 memFnCVRNE(T1, T2, T3) const volatile && noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T4 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T4 memFnNE(T1, T2, T3, T4) noexcept;
    T4 memFnCNE(T1, T2, T3, T4) const noexcept;
    T4 memFnVNE(T1, T2, T3, T4) volatile noexcept;
    T4 memFnCVNE(T1, T2, T3, T4) const volatile noexcept;
    T4 memFnLNE(T1, T2, T3, T4) & noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T5 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T5 memFnNE(T1, T2, T3, T4, T5) noexcept;
    T5 memFnCNE(T1, T2, T3, T4, T5) const noexcept;
    T5 memFnVNE(T1, T2, T3, T4, T5) volatile noexcept;
    T5 memFnCVNE(T1, T2, T3, T4, T5) const volatile noexcept;
    T5 memFnCLNE(T1, T2, T3, T4, T5) const & noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T6 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T6 memFnNE(T1, T2, T3, T4, T5, T6) noexcept;
    T6 memFnCNE(T1, T2, T3, T4, T5, T6) const noexcept;
    T6 memFnVNE(T1, T2, T3, T4, T5, T6) volatile noexcept;
    T6 memFnCVNE(T1, T2, T3, T4, T5, T6) const volatile noexcept;
    T6 memFnVLNE(T1, T2, T3, T4, T5, T6) volatile & noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T7 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T7 memFnNE(T1, T2, T3, T4, T5, T6, T7) noexcept;
    T7 memFnCNE(T1, T2, T3, T4, T5, T6, T7) const noexcept;
    T7 memFnVNE(T1, T2, T3, T4, T5, T6, T7) volatile noexcept;
    T7 memFnCVNE(T1, T2, T3, T4, T5, T6, T7) const volatile noexcept;
    T7 memFnCVLNE(T1, T2, T3, T4, T5, T6, T7) const volatile & noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T8 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T8 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8) noexcept;
    T8 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8) const noexcept;
    T8 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8) volatile noexcept;
    T8 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8) const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T9 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T9 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9) noexcept;
    T9 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9) const noexcept;
    T9 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9) volatile noexcept;
    T9 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9) const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T10 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T10 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) noexcept;
    T10 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) const noexcept;
    T10 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) volatile noexcept;
    T10 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10)
                  const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T11 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T11 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11) noexcept;
    T11 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11) const noexcept;
    T11 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11)
                 volatile noexcept;
    T11 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11)
                  const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T12 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T12 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12) noexcept;
    T12 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12)
                 const noexcept;
    T12 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12)
                 volatile noexcept;
    T12 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12)
                  const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T13 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T13 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13)
                noexcept;
    T13 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13)
                 const noexcept;
    T13 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13)
                 volatile noexcept;
    T13 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13)
                  const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T14 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T14 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14)
                noexcept;
    T14 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14)
                 const noexcept;
    T14 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14)
                 volatile noexcept;
    T14 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14)
                  const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

struct T15 {
#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
    T15 memFnNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14,
                T15) noexcept;
    T15 memFnCNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14,
                 T15) const noexcept;
    T15 memFnVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14,
                 T15) volatile noexcept;
    T15 memFnCVNE(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14,
                  T15) const volatile noexcept;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)
};

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
/// This non-member function is declared `noexcept`, to provide function types
/// that are not pointers to member functions.
void testFreeFnNE() noexcept;

typedef decltype(testFreeFnNE)  TestFreeFnNE;
typedef decltype(&testFreeFnNE) TestFreeFnPtrNE;

// `IS_CPP17` is `true` if `noexcept` is part of the type system, and `false`
// otherwise.
#if defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES)
const bool IS_CPP17 = true;
#else
const bool IS_CPP17 = false;
#endif
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

enum TestEnum { e_TEST_ENUM };

typedef T0 (T0::*TestMemFn0)();
typedef T1 (T1::*TestMemFn1)(T1);
typedef T2 (T2::*TestMemFn2)(T1, T2);
typedef T3 (T3::*TestMemFn3)(T1, T2, T3);
typedef T4 (T4::*TestMemFn4)(T1, T2, T3, T4);
typedef T5 (T5::*TestMemFn5)(T1, T2, T3, T4, T5);
typedef T6 (T6::*TestMemFn6)(T1, T2, T3, T4, T5, T6);
typedef T7 (T7::*TestMemFn7)(T1, T2, T3, T4, T5, T6, T7);
typedef T8 (T8::*TestMemFn8)(T1, T2, T3, T4, T5, T6, T7, T8);
typedef T9 (T9::*TestMemFn9)(T1, T2, T3, T4, T5, T6, T7, T8, T9);
typedef T10 (T10::*TestMemFn10)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10);
typedef T11 (T11::*TestMemFn11)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11);
typedef T12 (T12::*TestMemFn12)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                T12);
typedef T13 (T13::*TestMemFn13)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                T12, T13);
typedef T14 (T14::*TestMemFn14)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                T12, T13, T14);

typedef T0 (T0::*TestMemFn0C)() const;
typedef T1 (T1::*TestMemFn1C)(T1) const;
typedef T2 (T2::*TestMemFn2C)(T1, T2) const;
typedef T3 (T3::*TestMemFn3C)(T1, T2, T3) const;
typedef T4 (T4::*TestMemFn4C)(T1, T2, T3, T4) const;
typedef T5 (T5::*TestMemFn5C)(T1, T2, T3, T4, T5) const;
typedef T6 (T6::*TestMemFn6C)(T1, T2, T3, T4, T5, T6) const;
typedef T7 (T7::*TestMemFn7C)(T1, T2, T3, T4, T5, T6, T7) const;
typedef T8 (T8::*TestMemFn8C)(T1, T2, T3, T4, T5, T6, T7, T8) const;
typedef T9 (T9::*TestMemFn9C)(T1, T2, T3, T4, T5, T6, T7, T8, T9) const;
typedef T10 (T10::*TestMemFn10C)(T1, T2, T3, T4, T5, T6, T7, T8, T9,
                                 T10) const;
typedef T11 (T11::*TestMemFn11C)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                 T11) const;
typedef T12 (T12::*TestMemFn12C)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12) const;
typedef T13 (T13::*TestMemFn13C)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12, T13) const;
typedef T14 (T14::*TestMemFn14C)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12, T13, T14) const;

typedef T0 (T0::*TestMemFn0V)() volatile;
typedef T1 (T1::*TestMemFn1V)(T1) volatile;
typedef T2 (T2::*TestMemFn2V)(T1, T2) volatile;
typedef T3 (T3::*TestMemFn3V)(T1, T2, T3) volatile;
typedef T4 (T4::*TestMemFn4V)(T1, T2, T3, T4) volatile;
typedef T5 (T5::*TestMemFn5V)(T1, T2, T3, T4, T5) volatile;
typedef T6 (T6::*TestMemFn6V)(T1, T2, T3, T4, T5, T6) volatile;
typedef T7 (T7::*TestMemFn7V)(T1, T2, T3, T4, T5, T6, T7) volatile;
typedef T8 (T8::*TestMemFn8V)(T1, T2, T3, T4, T5, T6, T7, T8) volatile;
typedef T9 (T9::*TestMemFn9V)(T1, T2, T3, T4, T5, T6, T7, T8, T9) volatile;
typedef T10 (T10::*TestMemFn10V)(T1, T2, T3, T4, T5, T6, T7, T8, T9,
                                 T10) volatile;
typedef T11 (T11::*TestMemFn11V)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                 T11) volatile;
typedef T12 (T12::*TestMemFn12V)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12) volatile;
typedef T13 (T13::*TestMemFn13V)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12, T13) volatile;
typedef T14 (T14::*TestMemFn14V)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                 T12, T13, T14) volatile;

typedef T0 (T0::*TestMemFn0CV)() const volatile;
typedef T1 (T1::*TestMemFn1CV)(T1) const volatile;
typedef T2 (T2::*TestMemFn2CV)(T1, T2) const volatile;
typedef T3 (T3::*TestMemFn3CV)(T1, T2, T3) const volatile;
typedef T4 (T4::*TestMemFn4CV)(T1, T2, T3, T4) const volatile;
typedef T5 (T5::*TestMemFn5CV)(T1, T2, T3, T4, T5) const volatile;
typedef T6 (T6::*TestMemFn6CV)(T1, T2, T3, T4, T5, T6) const volatile;
typedef T7 (T7::*TestMemFn7CV)(T1, T2, T3, T4, T5, T6, T7) const volatile;
typedef T8 (T8::*TestMemFn8CV)(T1, T2, T3, T4, T5, T6, T7, T8) const volatile;
typedef T9 (T9::*TestMemFn9CV)(T1, T2, T3, T4, T5, T6, T7, T8,
                               T9) const volatile;
typedef T10 (T10::*TestMemFn10CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9,
                                  T10) const volatile;
typedef T11 (T11::*TestMemFn11CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                  T11) const volatile;
typedef T12 (T12::*TestMemFn12CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                  T12) const volatile;
typedef T13 (T13::*TestMemFn13CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                  T12, T13) const volatile;
typedef T14 (T14::*TestMemFn14CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                  T12, T13, T14) const volatile;

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
typedef decltype(&T0::memFnNE)  TestMemFn0NE;
typedef decltype(&T1::memFnNE)  TestMemFn1NE;
typedef decltype(&T2::memFnNE)  TestMemFn2NE;
typedef decltype(&T3::memFnNE)  TestMemFn3NE;
typedef decltype(&T4::memFnNE)  TestMemFn4NE;
typedef decltype(&T5::memFnNE)  TestMemFn5NE;
typedef decltype(&T6::memFnNE)  TestMemFn6NE;
typedef decltype(&T7::memFnNE)  TestMemFn7NE;
typedef decltype(&T8::memFnNE)  TestMemFn8NE;
typedef decltype(&T9::memFnNE)  TestMemFn9NE;
typedef decltype(&T10::memFnNE) TestMemFn10NE;
typedef decltype(&T11::memFnNE) TestMemFn11NE;
typedef decltype(&T12::memFnNE) TestMemFn12NE;
typedef decltype(&T13::memFnNE) TestMemFn13NE;
typedef decltype(&T14::memFnNE) TestMemFn14NE;

typedef decltype(&T0::memFnCNE)  TestMemFn0CNE;
typedef decltype(&T1::memFnCNE)  TestMemFn1CNE;
typedef decltype(&T2::memFnCNE)  TestMemFn2CNE;
typedef decltype(&T3::memFnCNE)  TestMemFn3CNE;
typedef decltype(&T4::memFnCNE)  TestMemFn4CNE;
typedef decltype(&T5::memFnCNE)  TestMemFn5CNE;
typedef decltype(&T6::memFnCNE)  TestMemFn6CNE;
typedef decltype(&T7::memFnCNE)  TestMemFn7CNE;
typedef decltype(&T8::memFnCNE)  TestMemFn8CNE;
typedef decltype(&T9::memFnCNE)  TestMemFn9CNE;
typedef decltype(&T10::memFnCNE) TestMemFn10CNE;
typedef decltype(&T11::memFnCNE) TestMemFn11CNE;
typedef decltype(&T12::memFnCNE) TestMemFn12CNE;
typedef decltype(&T13::memFnCNE) TestMemFn13CNE;
typedef decltype(&T14::memFnCNE) TestMemFn14CNE;

typedef decltype(&T0::memFnVNE)  TestMemFn0VNE;
typedef decltype(&T1::memFnVNE)  TestMemFn1VNE;
typedef decltype(&T2::memFnVNE)  TestMemFn2VNE;
typedef decltype(&T3::memFnVNE)  TestMemFn3VNE;
typedef decltype(&T4::memFnVNE)  TestMemFn4VNE;
typedef decltype(&T5::memFnVNE)  TestMemFn5VNE;
typedef decltype(&T6::memFnVNE)  TestMemFn6VNE;
typedef decltype(&T7::memFnVNE)  TestMemFn7VNE;
typedef decltype(&T8::memFnVNE)  TestMemFn8VNE;
typedef decltype(&T9::memFnVNE)  TestMemFn9VNE;
typedef decltype(&T10::memFnVNE) TestMemFn10VNE;
typedef decltype(&T11::memFnVNE) TestMemFn11VNE;
typedef decltype(&T12::memFnVNE) TestMemFn12VNE;
typedef decltype(&T13::memFnVNE) TestMemFn13VNE;
typedef decltype(&T14::memFnVNE) TestMemFn14VNE;

typedef decltype(&T0::memFnCVNE)  TestMemFn0CVNE;
typedef decltype(&T1::memFnCVNE)  TestMemFn1CVNE;
typedef decltype(&T2::memFnCVNE)  TestMemFn2CVNE;
typedef decltype(&T3::memFnCVNE)  TestMemFn3CVNE;
typedef decltype(&T4::memFnCVNE)  TestMemFn4CVNE;
typedef decltype(&T5::memFnCVNE)  TestMemFn5CVNE;
typedef decltype(&T6::memFnCVNE)  TestMemFn6CVNE;
typedef decltype(&T7::memFnCVNE)  TestMemFn7CVNE;
typedef decltype(&T8::memFnCVNE)  TestMemFn8CVNE;
typedef decltype(&T9::memFnCVNE)  TestMemFn9CVNE;
typedef decltype(&T10::memFnCVNE) TestMemFn10CVNE;
typedef decltype(&T11::memFnCVNE) TestMemFn11CVNE;
typedef decltype(&T12::memFnCVNE) TestMemFn12CVNE;
typedef decltype(&T13::memFnCVNE) TestMemFn13CVNE;
typedef decltype(&T14::memFnCVNE) TestMemFn14CVNE;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

typedef void TestVoidFunc0();
typedef void TestVoidFunc14(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12,
                            T13, T14);

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)

// member functions ref-qualified with `&&`
typedef T0 (T0::*TestMemFn0R)() &&;
typedef T1 (T1::*TestMemFn1CR)(T1) const &&;
typedef T2 (T2::*TestMemFn2VR)(T1, T2) volatile &&;
typedef T3 (T3::*TestMemFn3CVR)(T1, T2, T3) const volatile &&;

typedef decltype(&T0::memFnRNE)   TestMemFn0RNE;
typedef decltype(&T1::memFnCRNE)  TestMemFn1CRNE;
typedef decltype(&T2::memFnVRNE)  TestMemFn2VRNE;
typedef decltype(&T3::memFnCVRNE) TestMemFn3CVRNE;

// member functions ref-qualified with `&`
typedef T4 (T4::*TestMemFn4L)(T1, T2, T3, T4) &;
typedef T5 (T5::*TestMemFn5CL)(T1, T2, T3, T4, T5) const &;
typedef T6 (T6::*TestMemFn6VL)(T1, T2, T3, T4, T5, T6) volatile &;
typedef T7 (T7::*TestMemFn7CVL)(T1, T2, T3, T4, T5, T6, T7) const volatile &;

typedef decltype(&T4::memFnLNE)   TestMemFn4LNE;
typedef decltype(&T5::memFnCLNE)  TestMemFn5CLNE;
typedef decltype(&T6::memFnVLNE)  TestMemFn6VLNE;
typedef decltype(&T7::memFnCVLNE) TestMemFn7CVLNE;

// A `const volatile &&`-qualified member function having 127 parameters, and
// the corresponding `TypeList`, to show that there is no small upper bound on
// the number of parameters where variadic templates are available.
#define TEST_127_TYPES                                                        \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15,     \
    T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14

typedef T0 (T0::*TestMemFn127CVR)(TEST_127_TYPES) const volatile &&;
typedef bslmf::TypeList<TEST_127_TYPES> TestList127;

#undef TEST_127_TYPES

#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

// Pointers to member functions that are not supported in every build: more
// than 14 parameters needs variadic templates, and a C-style ellipsis is
// never supported.

typedef T15 (T15::*TestMemFn15)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11,
                                T12, T13, T14, T15);
typedef T15 (T15::*TestMemFn15C)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                 T11, T12, T13, T14, T15) const;
typedef T15 (T15::*TestMemFn15V)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                 T11, T12, T13, T14, T15) volatile;
typedef T15 (T15::*TestMemFn15CV)(T1, T2, T3, T4, T5, T6, T7, T8, T9, T10,
                                  T11, T12, T13, T14, T15) const volatile;

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
typedef decltype(&T15::memFnNE)   TestMemFn15NE;
typedef decltype(&T15::memFnCNE)  TestMemFn15CNE;
typedef decltype(&T15::memFnVNE)  TestMemFn15VNE;
typedef decltype(&T15::memFnCVNE) TestMemFn15CVNE;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

typedef T0 (T0::*TestEllipsis0)(...);
typedef T1 (T1::*TestEllipsis1)(T1, ...);
typedef T1 (T1::*TestEllipsis1C)(T1, ...) const;
typedef T1 (T1::*TestEllipsis1V)(T1, ...) volatile;
typedef T1 (T1::*TestEllipsis1CV)(T1, ...) const volatile;

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
typedef T1 (T1::*TestEllipsis1L)(T1, ...) &;
typedef T1 (T1::*TestEllipsis1CR)(T1, ...) const &&;

typedef decltype(&T1::ellipsisNE)   TestEllipsis1NE;
typedef decltype(&T1::ellipsisCVNE) TestEllipsis1CVNE;
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

// Types that are not pointers to member functions, including some that are
// easily confused with one.

struct TestIncomplete;

union TestUnion {
    int d_value;
};

/// This `struct` is implicitly convertible to a pointer to member function.
struct TestConvertsToMfp {
    operator TestMemFn0() const;
};

#if defined(BSLS_COMPILERFEATURES_FULL_CPP11)
enum class TestEnumClass { e_VALUE };
#endif // defined(BSLS_COMPILERFEATURES_FULL_CPP11)

//=============================================================================
//                  GLOBAL HELPER FUNCTIONS FOR TESTING
//-----------------------------------------------------------------------------

namespace {

/// Return `true`.  Overload resolution selects this function for an argument
/// whose type derives from `bsl::true_type`.
bool isTrueType(bsl::true_type)
{
    return true;
}

/// Return `false`.  Overload resolution selects this function for an
/// argument whose type derives from `bsl::false_type`.
bool isTrueType(bsl::false_type)
{
    return false;
}

/// Verify that `bslmf::IsMemberFunctionPointer` derives from `bsl::true_type`
/// if the specified `t_EXPECTED` is `true`, and from `bsl::false_type`
/// otherwise, for the specified `t_TYPE` and for each cv-qualification of
/// `t_TYPE`.  Report failures against the specified `line`.
template <class t_TYPE, bool t_EXPECTED>
void testIsMfp(int line)
{
    typedef typename bsl::add_const<t_TYPE>::type    CType;
    typedef typename bsl::add_volatile<t_TYPE>::type VType;
    typedef typename bsl::add_cv<t_TYPE>::type       CVType;

    ASSERTV(line, t_EXPECTED ==
                        isTrueType(bslmf::IsMemberFunctionPointer<t_TYPE>()));
    ASSERTV(line, t_EXPECTED ==
                         isTrueType(bslmf::IsMemberFunctionPointer<CType>()));
    ASSERTV(line, t_EXPECTED ==
                         isTrueType(bslmf::IsMemberFunctionPointer<VType>()));
    ASSERTV(line, t_EXPECTED ==
                        isTrueType(bslmf::IsMemberFunctionPointer<CVType>()));
}

// The following metafunctions each derive from `bsl::true_type` if the
// (template parameter) `t_TRAITS` has the named member, and from
// `bsl::false_type` otherwise.

template <class t_TRAITS, class t_VOID = void>
struct HasResultType : bsl::false_type {
};

template <class t_TRAITS>
struct HasResultType<
    t_TRAITS,
    typename bslmf::VoidType<typename t_TRAITS::ResultType>::type>
: bsl::true_type {
};

template <class t_TRAITS, class t_VOID = void>
struct HasClassType : bsl::false_type {
};

template <class t_TRAITS>
struct HasClassType<
    t_TRAITS,
    typename bslmf::VoidType<typename t_TRAITS::ClassType>::type>
: bsl::true_type {
};

template <class t_TRAITS, class t_VOID = void>
struct HasArgumentList : bsl::false_type {
};

template <class t_TRAITS>
struct HasArgumentList<
    t_TRAITS,
    typename bslmf::VoidType<typename t_TRAITS::ArgumentList>::type>
: bsl::true_type {
};

template <class t_TRAITS, class t_VOID = void>
struct HasIsLvalrefQualified : bsl::false_type {
};

template <class t_TRAITS>
struct HasIsLvalrefQualified<
    t_TRAITS,
    typename bslmf::VoidType<
        bsl::integral_constant<int, t_TRAITS::IS_LVALREF_QUALIFIED> >::type>
: bsl::true_type {
};

template <class t_TRAITS, class t_VOID = void>
struct HasIsRvalrefQualified : bsl::false_type {
};

template <class t_TRAITS>
struct HasIsRvalrefQualified<
    t_TRAITS,
    typename bslmf::VoidType<
        bsl::integral_constant<int, t_TRAITS::IS_RVALREF_QUALIFIED> >::type>
: bsl::true_type {
};

template <class t_TRAITS, class t_VOID = void>
struct HasIsNoexcept : bsl::false_type {
};

template <class t_TRAITS>
struct HasIsNoexcept<
    t_TRAITS,
    typename bslmf::VoidType<
        bsl::integral_constant<int, t_TRAITS::IS_NOEXCEPT> >::type>
: bsl::true_type {
};

/// This `struct` has every member that the `Has*` metafunctions detect.
struct TestAllMembers {
    typedef int ResultType;
    typedef int ClassType;
    typedef int ArgumentList;

    enum {
        IS_LVALREF_QUALIFIED = 0,
        IS_RVALREF_QUALIFIED = 0,
        IS_NOEXCEPT          = 0
    };
};

/// This `struct` has none of the members that the `Has*` metafunctions
/// detect.
struct TestNoMembers {
};

/// Verify that `bslmf::MemberFunctionPointerTraits<t_TYPE>`, for the
/// specified `t_TYPE`, provides `IS_MEMBER_FUNCTION_PTR` with a value of 0,
/// and none of the members provided for a supported member function pointer
/// type.  Report failures against the specified `line`.
template <class t_TYPE>
void checkNotSupported(int line)
{
    typedef bslmf::MemberFunctionPointerTraits<t_TYPE> X;

    ASSERTV(line, 0 == X::IS_MEMBER_FUNCTION_PTR);
    ASSERTV(line, !isTrueType(HasResultType<X>()));
    ASSERTV(line, !isTrueType(HasClassType<X>()));
    ASSERTV(line, !isTrueType(HasArgumentList<X>()));
    ASSERTV(line, !isTrueType(HasIsLvalrefQualified<X>()));
    ASSERTV(line, !isTrueType(HasIsRvalrefQualified<X>()));
    ASSERTV(line, !isTrueType(HasIsNoexcept<X>()));
}

/// Verify `checkNotSupported` for the specified `t_TYPE` and for each
/// cv-qualification of `t_TYPE`.  Report failures against the specified
/// `line`.
template <class t_TYPE>
void testNotSupported(int line)
{
    checkNotSupported<t_TYPE>(line);
    checkNotSupported<typename bsl::add_const<t_TYPE>::type>(line);
    checkNotSupported<typename bsl::add_volatile<t_TYPE>::type>(line);
    checkNotSupported<typename bsl::add_cv<t_TYPE>::type>(line);
}

/// Verify that `bslmf::MemberFunctionPointerTraits<t_TYPE>`, named in this
/// type-dependent context, provides `IS_MEMBER_FUNCTION_PTR` with a value of
/// 1, the specified `lvalref`, `rvalref`, and `isNoexcept` as the values of
/// `IS_LVALREF_QUALIFIED`, `IS_RVALREF_QUALIFIED`, and `IS_NOEXCEPT`, and the
/// specified `t_RESULT`, `t_CLASS`, and `t_ARGS` as `ResultType`,
/// `ClassType`, and `ArgumentList`.  Report failures against the specified
/// `line`.
template <class t_TYPE, class t_RESULT, class t_CLASS, class t_ARGS>
void testTraits(int line, int lvalref, int rvalref, int isNoexcept)
{
    typedef bslmf::MemberFunctionPointerTraits<t_TYPE> X;

    ASSERTV(line, 1          == X::IS_MEMBER_FUNCTION_PTR);
    ASSERTV(line, lvalref    == X::IS_LVALREF_QUALIFIED);
    ASSERTV(line, rvalref    == X::IS_RVALREF_QUALIFIED);
    ASSERTV(line, isNoexcept == X::IS_NOEXCEPT);
    ASSERTV(line, (bsl::is_same<t_RESULT, typename X::ResultType>::value));
    ASSERTV(line, (bsl::is_same<t_CLASS,  typename X::ClassType>::value));
    ASSERTV(line, (bsl::is_same<t_ARGS,   typename X::ArgumentList>::value));
}

}  // close unnamed namespace

//=============================================================================
//                              USAGE EXAMPLE
//-----------------------------------------------------------------------------

///Example 1: Decomposing a Member Function Pointer Type
/// - - - - - - - - - - - - - - - - - - - - - - - - - - -
// Suppose we have a class having a few member functions:
// ```
    struct Widget {
        int  size() const        { return 0; }
        void resize(int, bool)   {}
    };
// ```
//
///Example 2: Dispatching on Whether a Type Can Be Decomposed
/// - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
// Suppose we want a function that, given a pointer to a member function,
// returns the number of parameters of that member function, and, given any
// other argument, returns -1.  Because `bslmf::IsMemberFunctionPointer`
// derives from `bsl::true_type` or `bsl::false_type`, we can use it to select
// an implementation by overload resolution:
// ```
    template <class t_TYPE>
    int numParametersImp(bsl::true_type)
    {
        typedef bslmf::MemberFunctionPointerTraits<t_TYPE> Traits;
        return Traits::ArgumentList::LENGTH;
    }

    template <class t_TYPE>
    int numParametersImp(bsl::false_type)
    {
        return -1;
    }

    template <class t_TYPE>
    int numParameters(const t_TYPE&)
    {
        return numParametersImp<t_TYPE>(
                                  bslmf::IsMemberFunctionPointer<t_TYPE>());
    }
// ```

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

    (void)veryVerbose;          // suppress warning
    (void)veryVeryVerbose;      // suppress warning
    (void)veryVeryVeryVerbose;  // suppress warning

    setbuf(stdout, NULL);       // Use unbuffered output

    printf("TEST " __FILE__ " CASE %d\n", test);

    switch (test) { case 0:  // Zero is always the leading case.
      case 10: {
          //------------------------------------------------------------------
          // USAGE EXAMPLE
          //   Extracted from component header file.
          //
          // Concerns:
          // 1. The usage example provided in the component header file
          //    compiles, links, and runs as shown.
          //
          // Plan:
          // 1. Incorporate usage example from header into test driver,
          //    remove leading comment characters, and replace `assert` with
          //    `ASSERT`.  (C-1)
          //
          // Testing:
          //   USAGE EXAMPLE
          //------------------------------------------------------------------

          if (verbose) puts("\nUSAGE EXAMPLE"
                            "\n-------------");

// We can use `bslmf::MemberFunctionPointerTraits` to determine the class,
// result, and parameter types of a pointer to one of these member functions.
// Note that `ClassType` has the cv-qualification of the member function:
// ```
    typedef bslmf::MemberFunctionPointerTraits<int (Widget::*)() const>
                                                                  SizeTraits;

    ASSERT(1 == SizeTraits::IS_MEMBER_FUNCTION_PTR);
    ASSERT((bsl::is_same<int,              SizeTraits::ResultType  >::value));
    ASSERT((bsl::is_same<const Widget,     SizeTraits::ClassType   >::value));
    ASSERT((bsl::is_same<bslmf::TypeList0, SizeTraits::ArgumentList>::value));

    typedef bslmf::MemberFunctionPointerTraits<void (Widget::*)(int, bool)>
                                                                ResizeTraits;

    ASSERT(1 == ResizeTraits::IS_MEMBER_FUNCTION_PTR);
    ASSERT((bsl::is_same<void,   ResizeTraits::ResultType>::value));
    ASSERT((bsl::is_same<Widget, ResizeTraits::ClassType >::value));
    ASSERT((bsl::is_same<bslmf::TypeList2<int, bool>,
                         ResizeTraits::ArgumentList>::value));
// ```
// Finally, we call `numParameters` with pointers to the member functions of
// `Widget`, and with an `int`:
// ```
    ASSERT( 0 == numParameters(&Widget::size));
    ASSERT( 2 == numParameters(&Widget::resize));
    ASSERT(-1 == numParameters(42));
// ```
      } break;
      case 9: {
          //------------------------------------------------------------------
          // TESTING POINTER TO REF-QUALIFIED MEMBER FUNCTION
          //
          // Concerns:
          // 1. For a pointer to a `&`- or `&&`-qualified member function,
          //    `MemberFunctionPointerTraits` provides `IS_MEMBER_FUNCTION_PTR`
          //    with a value of 1, `IS_LVALREF_QUALIFIED` and
          //    `IS_RVALREF_QUALIFIED` reflecting the ref-qualifier,
          //    `IS_NOEXCEPT` with a value of 0, and the `ResultType`,
          //    `ClassType` (having the cv-qualification of the member
          //    function), and `ArgumentList` of the member function.
          //
          // 2. C-1 holds for a cv-qualified pointer type.
          //
          // 3. C-1..2 hold for member functions declared `noexcept`, with
          //    `IS_NOEXCEPT` having a value of 1 where `noexcept` is part of
          //    the type system (C++17 and later), and 0 where it is not (C++11
          //    and C++14).
          //
          // 4. C-1 holds for a member function having a large number of
          //    parameters, such as 127.
          //
          // 5. C-1..4 hold whether `MemberFunctionPointerTraits<T>` is named
          //    in a type-dependent context or a non-dependent context.
          //
          // Plan:
          // 1. For `&&`-qualified member functions having each
          //    cv-qualification, verify each member of
          //    `MemberFunctionPointerTraits`.  (C-1)
          //
          // 2. Repeat P-1 for a cv-qualified pointer type.  (C-2)
          //
          // 3. Repeat P-1..2 for member functions declared `noexcept`,
          //    obtaining their types with `decltype` (an exception
          //    specification may not appear in a `typedef` before C++17), and
          //    expecting `IS_NOEXCEPT` to equal `IS_CPP17`.  (C-3)
          //
          // 4. Repeat P-1..3 for `&`-qualified member functions.  (C-1..3)
          //
          // 5. For each type in P-1..4, also verify each member using
          //    `testTraits`, which names the trait in a type-dependent
          //    context.  (C-5)
          //
          // 6. Verify each member of `MemberFunctionPointerTraits` for a
          //    `const volatile &&`-qualified member function having 127
          //    parameters, in both a non-dependent and a type-dependent
          //    context, including that `ArgumentList` has a `LENGTH` of 127.
          //    (C-4..5)
          //
          // Testing:
          //   bslmf::MemberFunctionPointerTraits::IS_LVALREF_QUALIFIED
          //   bslmf::MemberFunctionPointerTraits::IS_RVALREF_QUALIFIED
          //   CONCERN: pointer to ref-qualified member function
          //------------------------------------------------------------------

          if (verbose) puts(
                         "\nTESTING POINTER TO REF-QUALIFIED MEMBER FUNCTION"
                         "\n------------------------------------------------");

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11

          // Ref-qualified with `&&`
          {
              typedef TestMemFn0R TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T0, T0, ListType>(L_, 0, 1, 0);
          }
          {
              typedef TestMemFn1CR TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T1, const T1, ListType>(L_, 0, 1, 0);
          }
          {
              typedef TestMemFn2VR TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T2, volatile T2, ListType>(L_, 0, 1, 0);
          }
          {
              typedef TestMemFn3CVR TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T3, const volatile T3, ListType>(
                                                                  L_, 0, 1, 0);
          }
          {
              typedef TestMemFn0R const TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T0, T0, ListType>(L_, 0, 1, 0);
          }
          {
              typedef TestMemFn0RNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T0, T0, ListType>(L_, 0, 1, IS_CPP17);
          }
          {
              typedef TestMemFn1CRNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T1, const T1, ListType>(L_, 0, 1, IS_CPP17);
          }
          {
              typedef TestMemFn2VRNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T2, volatile T2, ListType>(
                                                           L_, 0, 1, IS_CPP17);
          }
          {
              typedef TestMemFn3CVRNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T3, const volatile T3, ListType>(
                                                           L_, 0, 1, IS_CPP17);
          }
          {
              typedef TestMemFn0RNE const TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T0, T0, ListType>(L_, 0, 1, IS_CPP17);
          }

          // Ref-qualified with `&`
          {
              typedef TestMemFn4L TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T4, T4, ListType>(L_, 1, 0, 0);
          }
          {
              typedef TestMemFn5CL TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T5, const T5, ListType>(L_, 1, 0, 0);
          }
          {
              typedef TestMemFn6VL TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T6, volatile T6, ListType>(L_, 1, 0, 0);
          }
          {
              typedef TestMemFn7CVL TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T7, const volatile T7, ListType>(
                                                                  L_, 1, 0, 0);
          }
          {
              typedef TestMemFn4L volatile TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T4, T4, ListType>(L_, 1, 0, 0);
          }
          {
              typedef TestMemFn4LNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T4, T4, ListType>(L_, 1, 0, IS_CPP17);
          }
          {
              typedef TestMemFn5CLNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T5, const T5, ListType>(L_, 1, 0, IS_CPP17);
          }
          {
              typedef TestMemFn6VLNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T6, volatile T6, ListType>(
                                                           L_, 1, 0, IS_CPP17);
          }
          {
              typedef TestMemFn7CVLNE TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T7, const volatile T7, ListType>(
                                                           L_, 1, 0, IS_CPP17);
          }
          {
              typedef TestMemFn4LNE volatile TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(1==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T4, T4, ListType>(L_, 1, 0, IS_CPP17);
          }

          // 127 parameters
          {
              typedef TestMemFn127CVR TestType;
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef TestList127 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(1==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT(127==X::ArgumentList::LENGTH);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(const volatile T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, T0, const volatile T0, ListType>(
                                                                  L_, 0, 1, 0);
          }
#endif // BSLS_COMPILERFEATURES_FULL_CPP11
      } break;
      case 8: {
          //------------------------------------------------------------------
          // TESTING POINTER TO `const volatile` MEMBER FUNCTION
          //
          // Concerns:
          // 1. For a pointer to a `const volatile`-qualified member function,
          //    `MemberFunctionPointerTraits` provides `IS_MEMBER_FUNCTION_PTR`
          //    with a value of 1, `IS_LVALREF_QUALIFIED`,
          //    `IS_RVALREF_QUALIFIED`, and `IS_NOEXCEPT` with a value of 0,
          //    and the `ResultType`, `ClassType` (`const volatile`-qualified),
          //    and `ArgumentList` of the member function.  In C++03, this is
          //    limited to member functions having up to 14 parameters.
          //
          // 2. C-1 holds for member functions declared `noexcept`, with
          //    `IS_NOEXCEPT` having a value of 1 where `noexcept` is part of
          //    the type system (C++17 and later), and 0 where it is not (C++11
          //    and C++14).
          //
          // 3. C-1..2 hold whether `MemberFunctionPointerTraits<T>` is named
          //    in a type-dependent context or a non-dependent context.
          //
          // Plan:
          // 1. For pointers to `const volatile` member functions having 0 to
          //    14 parameters, and, other than in C++03, 15 parameters, verify
          //    each member of `MemberFunctionPointerTraits`.  (C-1)
          //
          // 2. Repeat P-1 for member functions declared `noexcept`, obtaining
          //    their types with `decltype`, and expecting `IS_NOEXCEPT` to
          //    equal `IS_CPP17`.  (C-2)
          //
          // 3. For each type in P-1..2, also verify each member using
          //    `testTraits`, which names the trait in a type-dependent
          //    context.  (C-3)
          //
          // Testing:
          //   CONCERN: pointer to `const volatile` member function
          //------------------------------------------------------------------

          if (verbose) puts(
                      "\nTESTING POINTER TO `const volatile` MEMBER FUNCTION"
                      "\n---------------------------------------------------");

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0CV> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(const volatile T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0CV, T0, const volatile T0, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1CV> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const volatile T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1CV, T1, const volatile T1, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2CV> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(const volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2CV, T2, const volatile T2, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3CV> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3CV, T3, const volatile T3, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4CV> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(const volatile T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4CV, T4, const volatile T4, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5CV> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const volatile T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5CV, T5, const volatile T5, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6CV> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(const volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6CV, T6, const volatile T6, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7CV> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7CV, T7, const volatile T7, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8CV> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(const volatile T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8CV, T8, const volatile T8, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9CV> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(const volatile T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9CV, T9, const volatile T9, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10CV> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(const volatile T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10CV, T10, const volatile T10, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11CV> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(const volatile T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11CV, T11, const volatile T11, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12CV> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(const volatile T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12CV, T12, const volatile T12, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13CV> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(const volatile T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13CV, T13, const volatile T13, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14CV> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(const volatile T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14CV, T14, const volatile T14, ListType>(
                                                                  L_, 0, 0, 0);
          }
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15CV> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(const volatile T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15CV, T15, const volatile T15, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0CVNE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(const volatile T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0CVNE, T0, const volatile T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1CVNE> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const volatile T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1CVNE, T1, const volatile T1, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2CVNE> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(const volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2CVNE, T2, const volatile T2, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3CVNE> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3CVNE, T3, const volatile T3, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4CVNE> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(const volatile T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4CVNE, T4, const volatile T4, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5CVNE> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const volatile T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5CVNE, T5, const volatile T5, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6CVNE> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(const volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6CVNE, T6, const volatile T6, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7CVNE> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7CVNE, T7, const volatile T7, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8CVNE> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(const volatile T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8CVNE, T8, const volatile T8, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9CVNE> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(const volatile T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9CVNE, T9, const volatile T9, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10CVNE> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(const volatile T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10CVNE, T10, const volatile T10, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11CVNE> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(const volatile T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11CVNE, T11, const volatile T11, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12CVNE> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(const volatile T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12CVNE, T12, const volatile T12, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13CVNE> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(const volatile T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13CVNE, T13, const volatile T13, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14CVNE> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(const volatile T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14CVNE, T14, const volatile T14, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15CVNE> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(const volatile T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15CVNE, T15, const volatile T15, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

      } break;
      case 7: {
          //------------------------------------------------------------------
          // TESTING POINTER TO `volatile` MEMBER FUNCTION
          //
          // Concerns:
          // 1. For a pointer to a `volatile`-qualified member function,
          //    `MemberFunctionPointerTraits` provides `IS_MEMBER_FUNCTION_PTR`
          //    with a value of 1, `IS_LVALREF_QUALIFIED`,
          //    `IS_RVALREF_QUALIFIED`, and `IS_NOEXCEPT` with a value of 0,
          //    and the `ResultType`, `ClassType` (`volatile`-qualified), and
          //    `ArgumentList` of the member function.  In C++03, this is
          //    limited to member functions having up to 14 parameters.
          //
          // 2. C-1 holds for member functions declared `noexcept`, with
          //    `IS_NOEXCEPT` having a value of 1 where `noexcept` is part of
          //    the type system (C++17 and later), and 0 where it is not (C++11
          //    and C++14).
          //
          // 3. C-1..2 hold whether `MemberFunctionPointerTraits<T>` is named
          //    in a type-dependent context or a non-dependent context.
          //
          // Plan:
          // 1. For pointers to `volatile` member functions having 0 to 14
          //    parameters, and, other than in C++03, 15 parameters, verify
          //    each member of `MemberFunctionPointerTraits`.  (C-1)
          //
          // 2. Repeat P-1 for member functions declared `noexcept`, obtaining
          //    their types with `decltype`, and expecting `IS_NOEXCEPT` to
          //    equal `IS_CPP17`.  (C-2)
          //
          // 3. For each type in P-1..2, also verify each member using
          //    `testTraits`, which names the trait in a type-dependent
          //    context.  (C-3)
          //
          // Testing:
          //   CONCERN: pointer to `volatile` member function
          //------------------------------------------------------------------

          if (verbose) puts("\nTESTING POINTER TO `volatile` MEMBER FUNCTION"
                            "\n---------------------------------------------");

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0V> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(volatile T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0V, T0, volatile T0, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1V> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(volatile T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1V, T1, volatile T1, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2V> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2V, T2, volatile T2, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3V> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3V, T3, volatile T3, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4V> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(volatile T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4V, T4, volatile T4, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5V> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(volatile T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5V, T5, volatile T5, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6V> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6V, T6, volatile T6, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7V> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7V, T7, volatile T7, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8V> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(volatile T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8V, T8, volatile T8, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9V> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(volatile T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9V, T9, volatile T9, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10V> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(volatile T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10V, T10, volatile T10, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11V> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(volatile T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11V, T11, volatile T11, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12V> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(volatile T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12V, T12, volatile T12, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13V> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(volatile T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13V, T13, volatile T13, ListType>(
                                                                  L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14V> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(volatile T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14V, T14, volatile T14, ListType>(
                                                                  L_, 0, 0, 0);
          }
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15V> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(volatile T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15V, T15, volatile T15, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0VNE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(volatile T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0VNE, T0, volatile T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1VNE> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(volatile T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1VNE, T1, volatile T1, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2VNE> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(volatile T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2VNE, T2, volatile T2, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3VNE> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(volatile T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3VNE, T3, volatile T3, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4VNE> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(volatile T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4VNE, T4, volatile T4, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5VNE> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(volatile T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5VNE, T5, volatile T5, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6VNE> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(volatile T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6VNE, T6, volatile T6, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7VNE> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(volatile T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7VNE, T7, volatile T7, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8VNE> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(volatile T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8VNE, T8, volatile T8, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9VNE> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(volatile T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9VNE, T9, volatile T9, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10VNE> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(volatile T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10VNE, T10, volatile T10, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11VNE> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(volatile T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11VNE, T11, volatile T11, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12VNE> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(volatile T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12VNE, T12, volatile T12, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13VNE> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(volatile T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13VNE, T13, volatile T13, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14VNE> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(volatile T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14VNE, T14, volatile T14, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15VNE> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(volatile T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15VNE, T15, volatile T15, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

      } break;
      case 6: {
          //------------------------------------------------------------------
          // TESTING POINTER TO `const` MEMBER FUNCTION
          //
          // Concerns:
          // 1. For a pointer to a `const`-qualified member function,
          //    `MemberFunctionPointerTraits` provides `IS_MEMBER_FUNCTION_PTR`
          //    with a value of 1, `IS_LVALREF_QUALIFIED`,
          //    `IS_RVALREF_QUALIFIED`, and `IS_NOEXCEPT` with a value of 0,
          //    and the `ResultType`, `ClassType` (`const`-qualified), and
          //    `ArgumentList` of the member function.  In C++03, this is
          //    limited to member functions having up to 14 parameters.
          //
          // 2. C-1 holds for member functions declared `noexcept`, with
          //    `IS_NOEXCEPT` having a value of 1 where `noexcept` is part of
          //    the type system (C++17 and later), and 0 where it is not (C++11
          //    and C++14).
          //
          // 3. C-1..2 hold whether `MemberFunctionPointerTraits<T>` is named
          //    in a type-dependent context or a non-dependent context.
          //
          // Plan:
          // 1. For pointers to `const` member functions having 0 to 14
          //    parameters, and, other than in C++03, 15 parameters, verify
          //    each member of `MemberFunctionPointerTraits`.  (C-1)
          //
          // 2. Repeat P-1 for member functions declared `noexcept`, obtaining
          //    their types with `decltype`, and expecting `IS_NOEXCEPT` to
          //    equal `IS_CPP17`.  (C-2)
          //
          // 3. For each type in P-1..2, also verify each member using
          //    `testTraits`, which names the trait in a type-dependent
          //    context.  (C-3)
          //
          // Testing:
          //   CONCERN: pointer to `const` member function
          //------------------------------------------------------------------

          if (verbose) puts("\nTESTING POINTER TO `const` MEMBER FUNCTION"
                            "\n------------------------------------------");
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0C> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(const T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0C, T0, const T0, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1C> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1C, T1, const T1, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2C> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(const T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2C, T2, const T2, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3C> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3C, T3, const T3, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4C> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(const T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4C, T4, const T4, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5C> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5C, T5, const T5, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6C> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(const T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6C, T6, const T6, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7C> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7C, T7, const T7, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8C> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(const T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8C, T8, const T8, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9C> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(const T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9C, T9, const T9, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10C> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(const T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10C, T10, const T10, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11C> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(const T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11C, T11, const T11, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12C> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(const T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12C, T12, const T12, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13C> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(const T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13C, T13, const T13, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14C> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(const T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14C, T14, const T14, ListType>(L_, 0, 0, 0);
          }
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15C> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(const T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15C, T15, const T15, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0CNE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(const T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0CNE, T0, const T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1CNE> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(const T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1CNE, T1, const T1, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2CNE> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(const T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2CNE, T2, const T2, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3CNE> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(const T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3CNE, T3, const T3, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4CNE> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(const T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4CNE, T4, const T4, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5CNE> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(const T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5CNE, T5, const T5, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6CNE> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(const T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6CNE, T6, const T6, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7CNE> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(const T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7CNE, T7, const T7, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8CNE> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(const T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8CNE, T8, const T8, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9CNE> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(const T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9CNE, T9, const T9, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10CNE> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(const T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10CNE, T10, const T10, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11CNE> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(const T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11CNE, T11, const T11, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12CNE> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(const T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12CNE, T12, const T12, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13CNE> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(const T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13CNE, T13, const T13, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14CNE> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(const T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14CNE, T14, const T14, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15CNE> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(const T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15CNE, T15, const T15, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

      } break;
      case 5: {
          //------------------------------------------------------------------
          // TESTING POINTER TO NON-CV-QUALIFIED MEMBER FUNCTION
          //
          // Concerns:
          // 1. For a pointer to a member function that is not cv-qualified,
          //    `MemberFunctionPointerTraits` provides `IS_MEMBER_FUNCTION_PTR`
          //    with a value of 1, `IS_LVALREF_QUALIFIED`,
          //    `IS_RVALREF_QUALIFIED`, and `IS_NOEXCEPT` with a value of 0,
          //    and the `ResultType`, `ClassType`, and `ArgumentList` of the
          //    member function.  In C++03, this is limited to member functions
          //    having up to 14 parameters.
          //
          // 2. C-1 holds for a cv-qualified pointer type.
          //
          // 3. C-1 holds for a member function of an incomplete class.
          //
          // 4. C-1..2 hold for member functions declared `noexcept`, with
          //    `IS_NOEXCEPT` having a value of 1 where `noexcept` is part of
          //    the type system (C++17 and later), and 0 where it is not (C++11
          //    and C++14).
          //
          // 5. C-1..4 hold whether `MemberFunctionPointerTraits<T>` is named
          //    in a type-dependent context or a non-dependent context.
          //
          // Plan:
          // 1. For pointers to member functions having 0 to 14 parameters,
          //    and, other than in C++03, 15 parameters, verify each member of
          //    `MemberFunctionPointerTraits`.  (C-1)
          //
          // 2. Repeat P-1 for each cv-qualification of the pointer type.
          //    (C-2)
          //
          // 3. Verify each member of `MemberFunctionPointerTraits` for a
          //    pointer to a member function of an incomplete class.  (C-3)
          //
          // 4. Repeat P-1..2 for member functions declared `noexcept`,
          //    obtaining their types with `decltype` (an exception
          //    specification may not appear in a `typedef` before C++17), and
          //    expecting `IS_NOEXCEPT` to equal `IS_CPP17`.  (C-4)
          //
          // 5. For each type in P-1..4, also verify each member using
          //    `testTraits`, which names the trait in a type-dependent
          //    context.  (C-5)
          //
          // Testing:
          //   bslmf::MemberFunctionPointerTraits::IS_NOEXCEPT
          //   bslmf::MemberFunctionPointerTraits::ArgumentList
          //   bslmf::MemberFunctionPointerTraits::ClassType
          //   bslmf::MemberFunctionPointerTraits::ResultType
          //   CONCERN: pointer to non-cv-qualified member function
          //------------------------------------------------------------------

          if (verbose) puts(
                      "\nTESTING POINTER TO NON-CV-QUALIFIED MEMBER FUNCTION"
                      "\n---------------------------------------------------");
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0, T0, T0, ListType>(L_, 0, 0, 0);
          }
          {
              typedef void (TestIncomplete::*TestType)();
              typedef bslmf::MemberFunctionPointerTraits<TestType> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(void, X::ResultType);
              ASSERT_SAME(TestIncomplete, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestType, void, TestIncomplete, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<const TestMemFn0> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<const TestMemFn0, T0, T0, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<
                                                       volatile TestMemFn0> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<volatile TestMemFn0, T0, T0, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<
                                                  const volatile TestMemFn0> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<const volatile TestMemFn0, T0, T0, ListType>(
                                                                  L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1, T1, T1, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2, T2, T2, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3, T3, T3, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4, T4, T4, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5, T5, T5, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6, T6, T6, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7, T7, T7, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8, T8, T8, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9, T9, T9, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10, T10, T10, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11, T11, T11, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12, T12, T12, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13, T13, T13, ListType>(L_, 0, 0, 0);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14, T14, T14, ListType>(L_, 0, 0, 0);
          }
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(0==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15, T15, T15, ListType>(L_, 0, 0, 0);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn0NE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn0NE, T0, T0, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<const TestMemFn0NE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<const TestMemFn0NE, T0, T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<volatile TestMemFn0NE>
                                                                             X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<volatile TestMemFn0NE, T0, T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<
                                                const volatile TestMemFn0NE> X;
              typedef bslmf::TypeList0 ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T0, X::ResultType);
              ASSERT_SAME(T0, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<const volatile TestMemFn0NE, T0, T0, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1NE> X;
              typedef bslmf::TypeList1<T1> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T1, X::ResultType);
              ASSERT_SAME(T1, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn1NE, T1, T1, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2NE> X;
              typedef bslmf::TypeList2<T1,T2> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T2, X::ResultType);
              ASSERT_SAME(T2, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn2NE, T2, T2, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn3NE> X;
              typedef bslmf::TypeList3<T1,T2,T3> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T3, X::ResultType);
              ASSERT_SAME(T3, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn3NE, T3, T3, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn4NE> X;
              typedef bslmf::TypeList4<T1,T2,T3,T4> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T4, X::ResultType);
              ASSERT_SAME(T4, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn4NE, T4, T4, ListType>(L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn5NE> X;
              typedef bslmf::TypeList5<T1,T2,T3,T4,T5> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T5, X::ResultType);
              ASSERT_SAME(T5, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn5NE, T5, T5, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn6NE> X;
              typedef bslmf::TypeList6<T1,T2,T3,T4,T5,T6> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T6, X::ResultType);
              ASSERT_SAME(T6, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn6NE, T6, T6, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn7NE> X;
              typedef bslmf::TypeList7<T1,T2,T3,T4,T5,T6,T7> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T7, X::ResultType);
              ASSERT_SAME(T7, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn7NE, T7, T7, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn8NE> X;
              typedef bslmf::TypeList8<T1,T2,T3,T4,T5,T6,T7,T8> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T8, X::ResultType);
              ASSERT_SAME(T8, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn8NE, T8, T8, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn9NE> X;
              typedef bslmf::TypeList9<T1,T2,T3,T4,T5,T6,T7,T8,T9> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T9, X::ResultType);
              ASSERT_SAME(T9, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn9NE, T9, T9, ListType>(L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn10NE> X;
              typedef bslmf::TypeList10<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T10, X::ResultType);
              ASSERT_SAME(T10, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn10NE, T10, T10, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn11NE> X;
              typedef bslmf::TypeList11<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T11, X::ResultType);
              ASSERT_SAME(T11, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn11NE, T11, T11, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn12NE> X;
              typedef bslmf::TypeList12<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,T12>
                  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T12, X::ResultType);
              ASSERT_SAME(T12, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn12NE, T12, T12, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn13NE> X;
              typedef bslmf::TypeList13<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13>  ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T13, X::ResultType);
              ASSERT_SAME(T13, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn13NE, T13, T13, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn14NE> X;
              typedef bslmf::TypeList14<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T14, X::ResultType);
              ASSERT_SAME(T14, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn14NE, T14, T14, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn15NE> X;
              typedef bslmf::TypeList15<T1,T2,T3,T4,T5,T6,T7,T8,T9,T10,T11,
                  T12,T13,T14,T15> ListType;
              ASSERT(1==X::IS_MEMBER_FUNCTION_PTR);
              ASSERT(0==X::IS_LVALREF_QUALIFIED);
              ASSERT(0==X::IS_RVALREF_QUALIFIED);
              ASSERT(IS_CPP17==X::IS_NOEXCEPT);
              ASSERT_SAME(T15, X::ResultType);
              ASSERT_SAME(T15, X::ClassType);
              ASSERT_SAME(ListType, X::ArgumentList);
              testTraits<TestMemFn15NE, T15, T15, ListType>(
                                                           L_, 0, 0, IS_CPP17);
          }
#endif // BSLS_COMPILERFEATURES_FULL_CPP11
      } break;
      case 4: {
          //------------------------------------------------------------------
          // TESTING UNSUPPORTED TYPES
          //
          // Concerns:
          // 1. For a `T` that is not a pointer to a member function,
          //    `MemberFunctionPointerTraits<T>` provides
          //    `IS_MEMBER_FUNCTION_PTR` with a value of 0.
          //
          // 2. For such a `T`, `MemberFunctionPointerTraits<T>` provides none
          //    of the members provided for a supported member function
          //    pointer type.
          //
          // 3. C-1..2 hold for a cv-qualified `T`.
          //
          // 4. C-1..3 hold for pointers to member functions that are not
          //    supported, i.e., with C-style ellipses or more function
          //    parameters than are supported (more than 14 in C++03),
          //    including member functions declared `noexcept`, whether or not
          //    `noexcept` is part of the type system.
          //
          // 5. C-1,3 hold whether `MemberFunctionPointerTraits<T>` is named in
          //    a type-dependent context or a non-dependent context.  Note that
          //    C-2 can be observed only in a type-dependent context.
          //
          // Plan:
          // 1. Using the `Has*` metafunctions (verified in case 2), define a
          //    function template, `testNotSupported<TYPE>`, that verifies
          //    C-1..2 for `TYPE` and for each cv-qualification of `TYPE`,
          //    naming the trait in a type-dependent context.  (C-3)
          //
          // 2. Using `testNotSupported`, verify a table of types
          //    representing each category of the type system.  (C-1..2)
          //
          // 3. Using `testNotSupported`, verify pointers to member functions
          //    having a C-style ellipsis, and, in C++03, having more than 14
          //    parameters.  (C-4)
          //
          // 4. Repeat P-2..3 using the `NOT_SUPPORTED` macro, which checks
          //    `IS_MEMBER_FUNCTION_PTR` for `TYPE` and for each
          //    cv-qualification of `TYPE`, with the trait named directly in
          //    the test case, a non-dependent context.  (C-5)
          //
          // Testing:
          //   bslmf::MemberFunctionPointerTraits::IS_MEMBER_FUNCTION_PTR
          //   CONCERN: unsupported-type instantiations are empty
          //------------------------------------------------------------------

          if (verbose) puts("\nTESTING UNSUPPORTED TYPES"
                            "\n-------------------------");

          if (verbose) puts("\tTypes that are not member function pointers.");

          // fundamental types
          testNotSupported<void          >(L_);
          testNotSupported<bool          >(L_);
          testNotSupported<char          >(L_);
          testNotSupported<int           >(L_);
          testNotSupported<double        >(L_);
          testNotSupported<bsl::nullptr_t>(L_);

          // enumeration and class types
          testNotSupported<TestEnum         >(L_);
          testNotSupported<T0               >(L_);
          testNotSupported<TestUnion        >(L_);
          testNotSupported<TestIncomplete   >(L_);
          testNotSupported<TestConvertsToMfp>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<TestEnumClass    >(L_);
#endif

          // array types
          testNotSupported<TestMemFn0[3]>(L_);
          testNotSupported<TestMemFn0[] >(L_);

          // pointer types
          testNotSupported<void *      >(L_);
          testNotSupported<TestMemFn0 *>(L_);

          // pointers to data members
          testNotSupported<TestMemFn0 T0::*   >(L_);
          testNotSupported<int TestIncomplete::*>(L_);

          // function types, and pointers and references to functions
          testNotSupported<TestVoidFunc0    >(L_);
          testNotSupported<TestVoidFunc0 *  >(L_);
          testNotSupported<TestVoidFunc0 &  >(L_);
          testNotSupported<TestVoidFunc14   >(L_);
          testNotSupported<TestVoidFunc14 * >(L_);
          testNotSupported<TestVoidFunc14 & >(L_);
          testNotSupported<int(T1)          >(L_);
          testNotSupported<int(...)         >(L_);
          testNotSupported<TestMemFn0()     >(L_);
          testNotSupported<int (*)(...)     >(L_);
          testNotSupported<TestMemFn0 (*)() >(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<int() const              >(L_);
          testNotSupported<int() volatile &         >(L_);
          testNotSupported<int(T1) const volatile &&>(L_);
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<TestFreeFnNE   >(L_);
          testNotSupported<TestFreeFnPtrNE>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          // reference types
          testNotSupported<TestMemFn0&      >(L_);
          testNotSupported<const TestMemFn0&>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<TestMemFn0&&     >(L_);
#endif

          if (verbose) puts("\tUnsupported pointers to member functions.");

          testNotSupported<TestEllipsis0  >(L_);
          testNotSupported<TestEllipsis1  >(L_);
          testNotSupported<TestEllipsis1C >(L_);
          testNotSupported<TestEllipsis1V >(L_);
          testNotSupported<TestEllipsis1CV>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<TestEllipsis1L >(L_);
          testNotSupported<TestEllipsis1CR>(L_);
#else
          testNotSupported<TestMemFn15    >(L_);
          testNotSupported<TestMemFn15C   >(L_);
          testNotSupported<TestMemFn15V   >(L_);
          testNotSupported<TestMemFn15CV  >(L_);
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testNotSupported<TestEllipsis1NE  >(L_);
          testNotSupported<TestEllipsis1CVNE>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          if (verbose) puts("\tNon-dependent context.");

          // Expand to an expression that is `true` if
          // `bslmf::MemberFunctionPointerTraits<T>::IS_MEMBER_FUNCTION_PTR` is
          // 0 for `T` being the specified `TYPE` and each cv-qualification of
          // `TYPE`.  Expanding this macro outside a template names the trait
          // in a non-dependent context.
#define NOT_SUPPORTED(TYPE)                                                   \
    (0 == bslmf::MemberFunctionPointerTraits<TYPE>::IS_MEMBER_FUNCTION_PTR && \
     0 == bslmf::MemberFunctionPointerTraits<                                 \
                  bsl::add_const<TYPE>::type>::IS_MEMBER_FUNCTION_PTR &&      \
     0 == bslmf::MemberFunctionPointerTraits<                                 \
                  bsl::add_volatile<TYPE>::type>::IS_MEMBER_FUNCTION_PTR &&   \
     0 == bslmf::MemberFunctionPointerTraits<                                 \
                  bsl::add_cv<TYPE>::type>::IS_MEMBER_FUNCTION_PTR)

          // fundamental types
          ASSERT(NOT_SUPPORTED(void));
          ASSERT(NOT_SUPPORTED(bool));
          ASSERT(NOT_SUPPORTED(char));
          ASSERT(NOT_SUPPORTED(int));
          ASSERT(NOT_SUPPORTED(double));
          ASSERT(NOT_SUPPORTED(bsl::nullptr_t));

          // enumeration and class types
          ASSERT(NOT_SUPPORTED(TestEnum));
          ASSERT(NOT_SUPPORTED(T0));
          ASSERT(NOT_SUPPORTED(TestUnion));
          ASSERT(NOT_SUPPORTED(TestIncomplete));
          ASSERT(NOT_SUPPORTED(TestConvertsToMfp));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(TestEnumClass));
#endif

          // array types
          ASSERT(NOT_SUPPORTED(TestMemFn0[3]));
          ASSERT(NOT_SUPPORTED(TestMemFn0[]));

          // pointer types
          ASSERT(NOT_SUPPORTED(void *));
          ASSERT(NOT_SUPPORTED(TestMemFn0 *));

          // pointers to data members
          ASSERT(NOT_SUPPORTED(TestMemFn0 T0::*));
          ASSERT(NOT_SUPPORTED(int TestIncomplete::*));

          // function types, and pointers and references to functions
          ASSERT(NOT_SUPPORTED(TestVoidFunc0));
          ASSERT(NOT_SUPPORTED(TestVoidFunc0 *));
          ASSERT(NOT_SUPPORTED(TestVoidFunc0 &));
          ASSERT(NOT_SUPPORTED(TestVoidFunc14));
          ASSERT(NOT_SUPPORTED(TestVoidFunc14 *));
          ASSERT(NOT_SUPPORTED(TestVoidFunc14 &));
          ASSERT(NOT_SUPPORTED(int(T1)));
          ASSERT(NOT_SUPPORTED(int(...)));
          ASSERT(NOT_SUPPORTED(TestMemFn0()));
          ASSERT(NOT_SUPPORTED(int (*)(...)));
          ASSERT(NOT_SUPPORTED(TestMemFn0 (*)()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(int() const));
          ASSERT(NOT_SUPPORTED(int() volatile &));
          ASSERT(NOT_SUPPORTED(int(T1) const volatile &&));
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(TestFreeFnNE));
          ASSERT(NOT_SUPPORTED(TestFreeFnPtrNE));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          // reference types
          ASSERT(NOT_SUPPORTED(TestMemFn0&));
          ASSERT(NOT_SUPPORTED(const TestMemFn0&));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(TestMemFn0&&));
#endif

          // unsupported pointers to member functions
          ASSERT(NOT_SUPPORTED(TestEllipsis0));
          ASSERT(NOT_SUPPORTED(TestEllipsis1));
          ASSERT(NOT_SUPPORTED(TestEllipsis1C));
          ASSERT(NOT_SUPPORTED(TestEllipsis1V));
          ASSERT(NOT_SUPPORTED(TestEllipsis1CV));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(TestEllipsis1L));
          ASSERT(NOT_SUPPORTED(TestEllipsis1CR));
#else
          ASSERT(NOT_SUPPORTED(TestMemFn15));
          ASSERT(NOT_SUPPORTED(TestMemFn15C));
          ASSERT(NOT_SUPPORTED(TestMemFn15V));
          ASSERT(NOT_SUPPORTED(TestMemFn15CV));
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(NOT_SUPPORTED(TestEllipsis1NE));
          ASSERT(NOT_SUPPORTED(TestEllipsis1CVNE));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#undef NOT_SUPPORTED
      } break;
      case 3: {
          //------------------------------------------------------------------
          // TESTING `IsMemberFunctionPointer`
          //
          // Concerns:
          // 1. `IsMemberFunctionPointer<T>` derives from `bsl::false_type` if
          //    `T` is not a pointer to a member function, for every category
          //    of the type system, including types easily confused with a
          //    pointer to a member function, such as a pointer to, reference
          //    to, or array of one.
          //
          // 2. `IsMemberFunctionPointer<T>` derives from `bsl::false_type` if
          //    `T` is a pointer to a member function having a C-style
          //    ellipsis, which is not supported.  In C++03, this also applies
          //    to member functions having more than 14 parameters.  This
          //    includes member functions declared `noexcept`, whether or not
          //    `noexcept` is part of the type system.
          //
          // 3. `IsMemberFunctionPointer<T>` derives from `bsl::true_type` if
          //    `T` is a pointer to a non-static member function, including a
          //    member of an incomplete class.  In C++03, this is limited to
          //    member functions having up to 14 parameters.
          //
          // 4. The result in C-3 holds for every cv-qualification of the
          //    member function.
          //
          // 5. The result in C-3 holds for `&`- and `&&`-qualified member
          //    functions.
          //
          // 6. The result in C-3 holds for member functions declared
          //    `noexcept`, both where `noexcept` is part of the type system
          //    (C++17 and later) and where it is not (C++11 and C++14).
          //
          // 7. The result for a cv-qualified `T` is the same as for `T`.
          //
          // 8. The results are the same whether `IsMemberFunctionPointer<T>`
          //    is named in a type-dependent context or a non-dependent
          //    context.
          //
          // 9. Other than in C++03, C-3 holds for a member function having a
          //    large number of parameters, such as 127.
          //
          // Plan:
          // 1. Define a function template, `testIsMfp<TYPE, EXPECTED>`, that
          //    passes an `IsMemberFunctionPointer<TYPE>` object to a function
          //    overloaded on `bsl::true_type` and `bsl::false_type`, verifies
          //    that the overload selected matches `EXPECTED`, and repeats that
          //    check for each cv-qualification of `TYPE`, naming the trait in
          //    a type-dependent context.  White-box:
          //    `IsMemberFunctionPointer` declares no members, so checking the
          //    derivation is sufficient.  (C-7)
          //
          // 2. Using `testIsMfp`, verify `false` for a table of types
          //    representing each category of the type system.  (C-1)
          //
          // 3. Verify `false` for pointers to member functions having a
          //    C-style ellipsis, for a representative sample of cv-, ref-,
          //    and `noexcept` qualifications.  (C-2)
          //
          // 4. Verify `true` for pointers to member functions having 0 to 14
          //    parameters, for each cv-qualification of the member function,
          //    and for a pointer to a member function of an incomplete class.
          //    Following each 14-parameter row, verify the corresponding
          //    15-parameter type, expecting `false` in C++03 and `true`
          //    otherwise.  (C-2..4)
          //
          // 5. Repeat P-4 for `&`- and `&&`-qualified member functions.  (C-5)
          //
          // 6. Repeat P-4 and P-5 for member functions declared `noexcept`,
          //    obtaining their types with `decltype` (an exception
          //    specification may not appear in a `typedef` before C++17).
          //    (C-6)
          //
          // 7. Repeat P-2..6 for each unqualified type, passing an
          //    `IsMemberFunctionPointer<TYPE>` object named directly in the
          //    test case, a non-dependent context, to `isTrueType`.  (C-8)
          //
          // 8. Other than in C++03, verify `true` for a `const volatile
          //    &&`-qualified member function having 127 parameters, in both
          //    a type-dependent and a non-dependent context.  (C-9)
          //
          // Testing:
          //   bslmf::IsMemberFunctionPointer
          //------------------------------------------------------------------

          if (verbose) puts("\nTESTING `IsMemberFunctionPointer`"
                            "\n---------------------------------");

          if (verbose) puts("\tTypes that are not member function pointers.");

          // fundamental types
          testIsMfp<void,           false>(L_);
          testIsMfp<bool,           false>(L_);
          testIsMfp<char,           false>(L_);
          testIsMfp<int,            false>(L_);
          testIsMfp<double,         false>(L_);
          testIsMfp<bsl::nullptr_t, false>(L_);

          // enumeration and class types
          testIsMfp<TestEnum,          false>(L_);
          testIsMfp<T0,                false>(L_);
          testIsMfp<TestUnion,         false>(L_);
          testIsMfp<TestIncomplete,    false>(L_);
          testIsMfp<TestConvertsToMfp, false>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestEnumClass,     false>(L_);
#endif

          // array types
          testIsMfp<TestMemFn0[3], false>(L_);
          testIsMfp<TestMemFn0[],  false>(L_);

          // pointer types
          testIsMfp<void *,       false>(L_);
          testIsMfp<TestMemFn0 *, false>(L_);

          // pointers to data members
          testIsMfp<TestMemFn0 T0::*,      false>(L_);
          testIsMfp<int TestIncomplete::*, false>(L_);

          // function types, and pointers and references to functions
          testIsMfp<TestVoidFunc0,    false>(L_);
          testIsMfp<TestVoidFunc0 *,  false>(L_);
          testIsMfp<TestVoidFunc0 &,  false>(L_);
          testIsMfp<TestVoidFunc14,   false>(L_);
          testIsMfp<TestVoidFunc14 *, false>(L_);
          testIsMfp<TestVoidFunc14 &, false>(L_);
          testIsMfp<int(T1),          false>(L_);
          testIsMfp<int(...),         false>(L_);
          testIsMfp<TestMemFn0(),     false>(L_);
          testIsMfp<int (*)(...),     false>(L_);
          testIsMfp<TestMemFn0 (*)(), false>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<int() const,               false>(L_);
          testIsMfp<int() volatile &,          false>(L_);
          testIsMfp<int(T1) const volatile &&, false>(L_);
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestFreeFnNE,    false>(L_);
          testIsMfp<TestFreeFnPtrNE, false>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          // reference types
          testIsMfp<TestMemFn0&,       false>(L_);
          testIsMfp<const TestMemFn0&, false>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestMemFn0&&,      false>(L_);
#endif

          if (verbose) puts("\tUnsupported pointers to member functions.");

          testIsMfp<TestEllipsis0,   false>(L_);
          testIsMfp<TestEllipsis1,   false>(L_);
          testIsMfp<TestEllipsis1C,  false>(L_);
          testIsMfp<TestEllipsis1V,  false>(L_);
          testIsMfp<TestEllipsis1CV, false>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestEllipsis1L,  false>(L_);
          testIsMfp<TestEllipsis1CR, false>(L_);
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestEllipsis1NE,   false>(L_);
          testIsMfp<TestEllipsis1CVNE, false>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          if (verbose) puts("\tPointers to member functions.");

          testIsMfp<TestMemFn0,  true>(L_);
          testIsMfp<TestMemFn1,  true>(L_);
          testIsMfp<TestMemFn2,  true>(L_);
          testIsMfp<TestMemFn3,  true>(L_);
          testIsMfp<TestMemFn4,  true>(L_);
          testIsMfp<TestMemFn5,  true>(L_);
          testIsMfp<TestMemFn6,  true>(L_);
          testIsMfp<TestMemFn7,  true>(L_);
          testIsMfp<TestMemFn8,  true>(L_);
          testIsMfp<TestMemFn9,  true>(L_);
          testIsMfp<TestMemFn10, true>(L_);
          testIsMfp<TestMemFn11, true>(L_);
          testIsMfp<TestMemFn12, true>(L_);
          testIsMfp<TestMemFn13, true>(L_);
          testIsMfp<TestMemFn14, true>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestMemFn15, true>(L_);
#else
          testIsMfp<TestMemFn15, false>(L_);
#endif

          testIsMfp<TestMemFn0C,  true>(L_);
          testIsMfp<TestMemFn1C,  true>(L_);
          testIsMfp<TestMemFn2C,  true>(L_);
          testIsMfp<TestMemFn3C,  true>(L_);
          testIsMfp<TestMemFn4C,  true>(L_);
          testIsMfp<TestMemFn5C,  true>(L_);
          testIsMfp<TestMemFn6C,  true>(L_);
          testIsMfp<TestMemFn7C,  true>(L_);
          testIsMfp<TestMemFn8C,  true>(L_);
          testIsMfp<TestMemFn9C,  true>(L_);
          testIsMfp<TestMemFn10C, true>(L_);
          testIsMfp<TestMemFn11C, true>(L_);
          testIsMfp<TestMemFn12C, true>(L_);
          testIsMfp<TestMemFn13C, true>(L_);
          testIsMfp<TestMemFn14C, true>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestMemFn15C, true>(L_);
#else
          testIsMfp<TestMemFn15C, false>(L_);
#endif

          testIsMfp<TestMemFn0V,  true>(L_);
          testIsMfp<TestMemFn1V,  true>(L_);
          testIsMfp<TestMemFn2V,  true>(L_);
          testIsMfp<TestMemFn3V,  true>(L_);
          testIsMfp<TestMemFn4V,  true>(L_);
          testIsMfp<TestMemFn5V,  true>(L_);
          testIsMfp<TestMemFn6V,  true>(L_);
          testIsMfp<TestMemFn7V,  true>(L_);
          testIsMfp<TestMemFn8V,  true>(L_);
          testIsMfp<TestMemFn9V,  true>(L_);
          testIsMfp<TestMemFn10V, true>(L_);
          testIsMfp<TestMemFn11V, true>(L_);
          testIsMfp<TestMemFn12V, true>(L_);
          testIsMfp<TestMemFn13V, true>(L_);
          testIsMfp<TestMemFn14V, true>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestMemFn15V, true>(L_);
#else
          testIsMfp<TestMemFn15V, false>(L_);
#endif

          testIsMfp<TestMemFn0CV,  true>(L_);
          testIsMfp<TestMemFn1CV,  true>(L_);
          testIsMfp<TestMemFn2CV,  true>(L_);
          testIsMfp<TestMemFn3CV,  true>(L_);
          testIsMfp<TestMemFn4CV,  true>(L_);
          testIsMfp<TestMemFn5CV,  true>(L_);
          testIsMfp<TestMemFn6CV,  true>(L_);
          testIsMfp<TestMemFn7CV,  true>(L_);
          testIsMfp<TestMemFn8CV,  true>(L_);
          testIsMfp<TestMemFn9CV,  true>(L_);
          testIsMfp<TestMemFn10CV, true>(L_);
          testIsMfp<TestMemFn11CV, true>(L_);
          testIsMfp<TestMemFn12CV, true>(L_);
          testIsMfp<TestMemFn13CV, true>(L_);
          testIsMfp<TestMemFn14CV, true>(L_);
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          testIsMfp<TestMemFn15CV, true>(L_);
#else
          testIsMfp<TestMemFn15CV, false>(L_);
#endif

          testIsMfp<void (TestIncomplete::*)(), true>(L_);

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          if (verbose) puts("\tRef-qualified member functions.");

          testIsMfp<TestMemFn0R,   true>(L_);
          testIsMfp<TestMemFn1CR,  true>(L_);
          testIsMfp<TestMemFn2VR,  true>(L_);
          testIsMfp<TestMemFn3CVR, true>(L_);
          testIsMfp<TestMemFn4L,   true>(L_);
          testIsMfp<TestMemFn5CL,  true>(L_);
          testIsMfp<TestMemFn6VL,  true>(L_);
          testIsMfp<TestMemFn7CVL, true>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          if (verbose) puts("\t`noexcept` member functions.");

          testIsMfp<TestMemFn0NE,  true>(L_);
          testIsMfp<TestMemFn1NE,  true>(L_);
          testIsMfp<TestMemFn2NE,  true>(L_);
          testIsMfp<TestMemFn3NE,  true>(L_);
          testIsMfp<TestMemFn4NE,  true>(L_);
          testIsMfp<TestMemFn5NE,  true>(L_);
          testIsMfp<TestMemFn6NE,  true>(L_);
          testIsMfp<TestMemFn7NE,  true>(L_);
          testIsMfp<TestMemFn8NE,  true>(L_);
          testIsMfp<TestMemFn9NE,  true>(L_);
          testIsMfp<TestMemFn10NE, true>(L_);
          testIsMfp<TestMemFn11NE, true>(L_);
          testIsMfp<TestMemFn12NE, true>(L_);
          testIsMfp<TestMemFn13NE, true>(L_);
          testIsMfp<TestMemFn14NE, true>(L_);
          testIsMfp<TestMemFn15NE, true>(L_);

          testIsMfp<TestMemFn0CNE,  true>(L_);
          testIsMfp<TestMemFn1CNE,  true>(L_);
          testIsMfp<TestMemFn2CNE,  true>(L_);
          testIsMfp<TestMemFn3CNE,  true>(L_);
          testIsMfp<TestMemFn4CNE,  true>(L_);
          testIsMfp<TestMemFn5CNE,  true>(L_);
          testIsMfp<TestMemFn6CNE,  true>(L_);
          testIsMfp<TestMemFn7CNE,  true>(L_);
          testIsMfp<TestMemFn8CNE,  true>(L_);
          testIsMfp<TestMemFn9CNE,  true>(L_);
          testIsMfp<TestMemFn10CNE, true>(L_);
          testIsMfp<TestMemFn11CNE, true>(L_);
          testIsMfp<TestMemFn12CNE, true>(L_);
          testIsMfp<TestMemFn13CNE, true>(L_);
          testIsMfp<TestMemFn14CNE, true>(L_);
          testIsMfp<TestMemFn15CNE, true>(L_);

          testIsMfp<TestMemFn0VNE,  true>(L_);
          testIsMfp<TestMemFn1VNE,  true>(L_);
          testIsMfp<TestMemFn2VNE,  true>(L_);
          testIsMfp<TestMemFn3VNE,  true>(L_);
          testIsMfp<TestMemFn4VNE,  true>(L_);
          testIsMfp<TestMemFn5VNE,  true>(L_);
          testIsMfp<TestMemFn6VNE,  true>(L_);
          testIsMfp<TestMemFn7VNE,  true>(L_);
          testIsMfp<TestMemFn8VNE,  true>(L_);
          testIsMfp<TestMemFn9VNE,  true>(L_);
          testIsMfp<TestMemFn10VNE, true>(L_);
          testIsMfp<TestMemFn11VNE, true>(L_);
          testIsMfp<TestMemFn12VNE, true>(L_);
          testIsMfp<TestMemFn13VNE, true>(L_);
          testIsMfp<TestMemFn14VNE, true>(L_);
          testIsMfp<TestMemFn15VNE, true>(L_);

          testIsMfp<TestMemFn0CVNE,  true>(L_);
          testIsMfp<TestMemFn1CVNE,  true>(L_);
          testIsMfp<TestMemFn2CVNE,  true>(L_);
          testIsMfp<TestMemFn3CVNE,  true>(L_);
          testIsMfp<TestMemFn4CVNE,  true>(L_);
          testIsMfp<TestMemFn5CVNE,  true>(L_);
          testIsMfp<TestMemFn6CVNE,  true>(L_);
          testIsMfp<TestMemFn7CVNE,  true>(L_);
          testIsMfp<TestMemFn8CVNE,  true>(L_);
          testIsMfp<TestMemFn9CVNE,  true>(L_);
          testIsMfp<TestMemFn10CVNE, true>(L_);
          testIsMfp<TestMemFn11CVNE, true>(L_);
          testIsMfp<TestMemFn12CVNE, true>(L_);
          testIsMfp<TestMemFn13CVNE, true>(L_);
          testIsMfp<TestMemFn14CVNE, true>(L_);
          testIsMfp<TestMemFn15CVNE, true>(L_);

          testIsMfp<TestMemFn0RNE,   true>(L_);
          testIsMfp<TestMemFn1CRNE,  true>(L_);
          testIsMfp<TestMemFn2VRNE,  true>(L_);
          testIsMfp<TestMemFn3CVRNE, true>(L_);
          testIsMfp<TestMemFn4LNE,   true>(L_);
          testIsMfp<TestMemFn5CLNE,  true>(L_);
          testIsMfp<TestMemFn6VLNE,  true>(L_);
          testIsMfp<TestMemFn7CVLNE, true>(L_);
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          if (verbose) puts("\tNon-dependent context.");

          using bslmf::IsMemberFunctionPointer;

          // fundamental types
          ASSERT(!isTrueType(IsMemberFunctionPointer<void>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<bool>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<char>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<int>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<double>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<bsl::nullptr_t>()));

          // enumeration and class types
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEnum>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<T0>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestUnion>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestIncomplete>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestConvertsToMfp>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEnumClass>()));
#endif

          // array types
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0[3]>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0[]>()));

          // pointer types
          ASSERT(!isTrueType(IsMemberFunctionPointer<void *>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0 *>()));

          // pointers to data members
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0 T0::*>()));
          ASSERT(!isTrueType(
                     IsMemberFunctionPointer<int TestIncomplete::*>()));

          // function types, and pointers and references to functions
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc0>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc0 *>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc0 &>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc14>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc14 *>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestVoidFunc14 &>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<int(T1)>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<int(...)>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0()>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<int (*)(...)>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0 (*)()>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<int() const>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<int() volatile &>()));
          ASSERT(!isTrueType(
                     IsMemberFunctionPointer<int(T1) const volatile &&>()));
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestFreeFnNE>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestFreeFnPtrNE>()));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          // reference types
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0&>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<const TestMemFn0&>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn0&&>()));
#endif

          // unsupported pointers to member functions
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis0>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1C>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1V>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1CV>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1L>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1CR>()));
#endif
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1NE>()));
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestEllipsis1CVNE>()));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

          // pointers to member functions
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15>()));
#else
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn15>()));
#endif

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13C>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14C>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15C>()));
#else
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn15C>()));
#endif

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13V>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14V>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15V>()));
#else
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn15V>()));
#endif

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13CV>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14CV>()));
#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15CV>()));
#else
          ASSERT(!isTrueType(IsMemberFunctionPointer<TestMemFn15CV>()));
#endif

          ASSERT( isTrueType(
                     IsMemberFunctionPointer<void (TestIncomplete::*)()>()));

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0R>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1CR>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2VR>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3CVR>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4L>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5CL>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6VL>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7CVL>()));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14NE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15NE>()));

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14CNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15CNE>()));

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14VNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15VNE>()));

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn8CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn9CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn10CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn11CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn12CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn13CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn14CVNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn15CVNE>()));

          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn0RNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn1CRNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn2VRNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn3CVRNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn4LNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn5CLNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn6VLNE>()));
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn7CVLNE>()));
#endif // BSLS_COMPILERFEATURES_FULL_CPP11

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11
          if (verbose) puts("\t127 parameters.");

          testIsMfp<TestMemFn127CVR, true>(L_);
          ASSERT( isTrueType(IsMemberFunctionPointer<TestMemFn127CVR>()));
#endif
      } break;
      case 2: {
          //------------------------------------------------------------------
          // TESTING TEST MACHINERY
          //
          // Concerns:
          // 1. `isTrueType` returns `true` for a `bsl::true_type` argument,
          //    and `false` for a `bsl::false_type` argument.
          //
          // 2. `isTrueType` selects its overload by derivation, so an
          //    argument whose type derives from `bsl::true_type` or
          //    `bsl::false_type` selects the corresponding overload.
          //
          // 3. Each `Has*` metafunction derives from `bsl::true_type` for a
          //    type having the named member, and from `bsl::false_type` for a
          //    type that does not.
          //
          // Plan:
          // 1. Call `isTrueType` with `bsl::true_type` and `bsl::false_type`
          //    objects, and verify the result.  (C-1)
          //
          // 2. Define classes that derive from `bsl::true_type` and
          //    `bsl::false_type`, call `isTrueType` with objects of those
          //    classes, and verify the result.  (C-2)
          //
          // 3. Apply each `Has*` metafunction to `TestAllMembers`, which has
          //    every member, and to `TestNoMembers`, which has none, and
          //    verify the result.  (C-3)
          //
          // Testing:
          //   TEST MACHINERY
          //------------------------------------------------------------------

          if (verbose) puts("\nTESTING TEST MACHINERY"
                            "\n----------------------");

          ASSERT( isTrueType(bsl::true_type()));
          ASSERT(!isTrueType(bsl::false_type()));

          struct DerivedTrue  : bsl::true_type  {};
          struct DerivedFalse : bsl::false_type {};

          ASSERT( isTrueType(DerivedTrue()));
          ASSERT(!isTrueType(DerivedFalse()));

          ASSERT( isTrueType(HasResultType<TestAllMembers>()));
          ASSERT( isTrueType(HasClassType<TestAllMembers>()));
          ASSERT( isTrueType(HasArgumentList<TestAllMembers>()));
          ASSERT( isTrueType(HasIsLvalrefQualified<TestAllMembers>()));
          ASSERT( isTrueType(HasIsRvalrefQualified<TestAllMembers>()));
          ASSERT( isTrueType(HasIsNoexcept<TestAllMembers>()));

          ASSERT(!isTrueType(HasResultType<TestNoMembers>()));
          ASSERT(!isTrueType(HasClassType<TestNoMembers>()));
          ASSERT(!isTrueType(HasArgumentList<TestNoMembers>()));
          ASSERT(!isTrueType(HasIsLvalrefQualified<TestNoMembers>()));
          ASSERT(!isTrueType(HasIsRvalrefQualified<TestNoMembers>()));
          ASSERT(!isTrueType(HasIsNoexcept<TestNoMembers>()));
      } break;
      case 1: {
          //------------------------------------------------------------------
          // BREATHING TEST
          //   This case exercises (but does not fully test) basic
          //   functionality.
          //
          // Concerns:
          // 1. The metafunctions are sufficiently functional to enable
          //    comprehensive testing in subsequent test cases.
          //
          // Plan:
          // 1. Directly, without test machinery, verify that two obvious
          //    types that are not member function pointers are reported as
          //    such.  (C-1)
          //
          // 2. Directly, without test machinery, verify the reported traits of
          //    pointers to a non-cv-qualified and a `const` member function.
          //    (C-1)
          //
          // Testing:
          //   BREATHING TEST
          //------------------------------------------------------------------

          if (verbose) puts("\nBREATHING TEST"
                            "\n--------------");

          ASSERT(0 == bslmf::IsMemberFunctionPointer<int>::value);
          ASSERT(0 == bslmf::MemberFunctionPointerTraits<
                                               int>::IS_MEMBER_FUNCTION_PTR);

          ASSERT(0 == bslmf::IsMemberFunctionPointer<int T0::*>::value);
          ASSERT(0 == bslmf::MemberFunctionPointerTraits<
                                         int T0::*>::IS_MEMBER_FUNCTION_PTR);

          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn2> X;

              ASSERT(1 == bslmf::IsMemberFunctionPointer<TestMemFn2>::value);
              ASSERT(1 == X::IS_MEMBER_FUNCTION_PTR);
              ASSERT((bsl::is_same<T2, X::ResultType>::value));
              ASSERT((bsl::is_same<T2, X::ClassType>::value));
              ASSERT((bsl::is_same<bslmf::TypeList2<T1, T2>,
                                   X::ArgumentList>::value));
          }
          {
              typedef bslmf::MemberFunctionPointerTraits<TestMemFn1C> X;

              ASSERT(1 == bslmf::IsMemberFunctionPointer<TestMemFn1C>::value);
              ASSERT(1 == X::IS_MEMBER_FUNCTION_PTR);
              ASSERT((bsl::is_same<T1, X::ResultType>::value));
              ASSERT((bsl::is_same<const T1, X::ClassType>::value));
              ASSERT((bsl::is_same<bslmf::TypeList1<T1>,
                                   X::ArgumentList>::value));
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
// Copyright 2013-2017 Bloomberg Finance L.P.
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
