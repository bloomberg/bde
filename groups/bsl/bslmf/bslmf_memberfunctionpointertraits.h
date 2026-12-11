// bslmf_memberfunctionpointertraits.h                                -*-C++-*-
#ifndef INCLUDED_BSLMF_MEMBERFUNCTIONPOINTERTRAITS
#define INCLUDED_BSLMF_MEMBERFUNCTIONPOINTERTRAITS

#include <bsls_ident.h>
BSLS_IDENT("$Id: $")

//@PURPOSE: Provide metafunctions to detect member function pointer traits.
//
//@CLASSES:
//  bslmf::MemberFunctionPointerTraits: metafunction for detecting member
//  function pointer traits
//  bslmf::IsMemberFunctionPointer: metafunction to determine whether a type
//  is a member function pointer
//
//@SEE_ALSO: bslmf_functionpointertraits, bslmf_ismemberfunctionpointer
//
//@DESCRIPTION: This component provides metafunctions for determining the
// traits of a member function pointer.  Two metafunctions are provided:
// `bslmf::IsMemberFunctionPointer` and `bslmf::MemberFunctionPointerTraits`.
// `bslmf::IsMemberFunctionPointer` tests whether a given type is a supported
// member function pointer.  `bslmf::MemberFunctionPointerTraits` determines
// the traits of a member function pointer type, including the type of the
// object that it is a member of, its result type, and the type of its list of
// arguments.
//
// Note that, in order to support pre-C++11 compilers in a manageable way, only
// member functions with up to 14 arguments and no C-style (varargs) ellipsis
// are supported on all platforms by this component.  When variadic templates
// are available, any number of arguments are supported.  C-style ellipses are
// not supported by this component at all.  To identify all member function
// pointers see {`bslmf_ismemberfunctionpointer`}.
//
///Usage
///-----
// Define the following function types:
// ```
// typedef void (*VoidFunc0)();
// ```
// and the following `struct` with the following members:
// ```
// struct MyTestClass {
//     static void voidFunc0() {}
//     int func1(int) { return 0; }
//     int func2(int, int) { return 1; }
// };
// ```
// In order to deduce the types of `voidFunc0` and `func1`, we will use the C++
// template system to get two auxiliary functions:
// ```
// template <class t_TYPE>
// void checkNotMemberFunctionPointer(t_TYPE object)
// {
//     assert(0 == bslmf::IsMemberFunctionPointer<t_TYPE>::value);
// }
//
// template <class t_BSLMF_RETURN, class t_ARGS, class t_TYPE>
// void checkMemberFunctionPointer(t_TYPE object)
// {
//     assert(1 == bslmf::IsMemberFunctionPointer<t_TYPE>::value);
//     typedef typename bslmf::MemberFunctionPointerTraits<t_TYPE>::ResultType
//         ResultType;
//     typedef typename
//                    bslmf::MemberFunctionPointerTraits<t_TYPE>::ArgumentList
//         ArgumentList;
//     assert(1 == (bsl::is_same<ResultType, t_BSLMF_RETURN>::value));
//     assert(1 == (bsl::is_same<ArgumentList, t_ARGS>::value));
// }
// ```
// The following program should compile and run without errors:
// ```
// void usageExample()
// {
//     assert(0 == bslmf::IsMemberFunctionPointer<int>::value);
//     assert(0 == bslmf::IsMemberFunctionPointer<int>::value);
//
//     checkNotMemberFunctionPointer(&MyTestClass::voidFunc0);
//     checkMemberFunctionPointer<int, bslmf::TypeList1<int> >(
//                                                       &MyTestClass::func1);
//     checkMemberFunctionPointer<int, bslmf::TypeList2<int, int> >(
//                                                       &MyTestClass::func2);
// }
// ```

#include <bslscm_version.h>

#include <bslmf_if.h>
#include <bslmf_integralconstant.h>
#include <bslmf_removecv.h>
#include <bslmf_tag.h>
#include <bslmf_typelist.h>

#include <bsls_compilerfeatures.h>

#if BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES
// clang-format off
// Include version that can be compiled with C++03
// Generated on Fri Dec 11 20:33:03 2026
// Command line: sim_cpp11_features bslmf_memberfunctionpointertraits.h

# define COMPILING_BSLMF_MEMBERFUNCTIONPOINTERTRAITS_H
# include <bslmf_memberfunctionpointertraits_cpp03.h>
# undef COMPILING_BSLMF_MEMBERFUNCTIONPOINTERTRAITS_H

// clang-format on
#else

namespace BloombergLP {
namespace bslmf {

/// Forward declaration.
template <class t_PROTOTYPE, class t_TEST_PROTOTYPE>
struct MemberFunctionPointerTraits_Imp;

                     // ==================================
                     // struct MemberFunctionPointerTraits
                     // ==================================

/// This metafunction determines the traits of the specified (template
/// parameter) `t_PROTOTYPE`, if it is a supported member function pointer
/// type, including the type of the object that it is a member of, its result
/// type, and the type of its list of arguments.  Otherwise, it provides only
/// `IS_MEMBER_FUNCTION_PTR`, with a value of 0.
template <class t_PROTOTYPE>
struct MemberFunctionPointerTraits
: public MemberFunctionPointerTraits_Imp<
      typename bsl::remove_cv<t_PROTOTYPE>::type,
      typename bsl::remove_cv<t_PROTOTYPE>::type> {
};

                       // ==============================
                       // struct IsMemberFunctionPointer
                       // ==============================

/// This `struct` template derives from `bsl::true_type` if the specified
/// (template parameter) `t_PROTOTYPE` is a supported member function pointer
/// type, and from `bsl::false_type` otherwise.
template <class t_PROTOTYPE>
struct IsMemberFunctionPointer
: bsl::integral_constant<
      bool,
      MemberFunctionPointerTraits<t_PROTOTYPE>::IS_MEMBER_FUNCTION_PTR> {
};

// ---- Anything below this line is implementation specific.  Do not use. ----

                         // ==========================
                         // Unsupported Configurations
                         // ==========================

#if defined(BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS) &&                  \
    !defined(BSLS_COMPILERFEATURES_SUPPORT_VARIADIC_TEMPLATES)
    // All of our compilers that support reference qualifiers also support
    // variadic templates.  It would be wasteful to do a variadic expansion
    // that would never be used.  Thus, we exclude this code from expansion by
    // `sim_cpp11_features` and verify that if reference qualifiers are
    // supported then variadics are supported, too.
#   error Feature not supported for compilers without variadic templates
#endif

#if defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES) &&                  \
    !defined(BSLS_COMPILERFEATURES_SUPPORT_VARIADIC_TEMPLATES)
    // All of our compilers which identify `noexcept` as part of the type
    // system (a C++17 piece of functionality) similarly also support variadic
    // templates, so we refrain from having the dead code to support this case.
#   error Feature not supported for compilers without variadic templates
#endif

                // -------------------------------------------
                // class MemberFunctionPointerTraits_ClassType
                // -------------------------------------------

#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES // $var-args=14

/// This `class` determines whether the specified `t_PROTOTYPE` is a
/// `const`, `volatile` or `noexcept` member function of the specified
/// `t_TYPE`.  The `Type` member is a correctly const and/or volatile
/// qualified version of `t_TYPE`.  This metafunction is necessary because
/// some old compilers do not correctly dispatch to the correct partial
/// specialization of `MemberFunctionPointerTraits_Imp` based on
/// cv-qualification of the member-function pointer.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
class MemberFunctionPointerTraits_ClassType {

    typedef Tag<0> NonCVTag;            // non-`const`, non-`volatile`
    typedef Tag<1> ConstTag;            // `const`
    typedef Tag<2> VolTag;              // `volatile`
    typedef Tag<3> ConstVolTag;         // `const volatile`
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES && \
    defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES)
    typedef Tag<4> NonCVNoExceptTag;    // non-`const`, non-`volatile`,
                                        // `noexcept`
    typedef Tag<5> ConstNoExceptTag;    // `const`, `noexcept`
    typedef Tag<6> VolNoExceptTag;      // `volatile`, `noexcept`
    typedef Tag<7> ConstVolNoExceptTag; // `const`, `volatile`, `noexcept`
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

    static NonCVTag test(t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...));
    static ConstTag test(t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const);
    static VolTag test(t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile);
    static ConstVolTag test(
                         t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const volatile);
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES &&                         \
    defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES)
    static NonCVNoExceptTag test(
                               t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) noexcept);
    static ConstNoExceptTag test(
                         t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const noexcept);
    static VolNoExceptTag test(
                      t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile noexcept);
    static ConstVolNoExceptTag test(t_BSLMF_RETURN(t_TYPE::*)(t_ARGS...)
                                                      const volatile noexcept);
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

  public:
    // TYPES
    enum {
        IS_CONST    = (BSLMF_TAG_TO_UINT((test)((t_PROTOTYPE)0)) & 1) != 0,
        IS_VOLATILE = (BSLMF_TAG_TO_UINT((test)((t_PROTOTYPE)0)) & 2) != 0
    };

    /// Depending on `IS_CONST`, add or do not add a const qualifier to
    /// `t_TYPE`.
    typedef typename If<IS_CONST, const t_TYPE, t_TYPE>::Type CType;

    /// Depending on `IS_VOLATILE`, add or do not add a volatile qualifier
    /// to `t_TYPE`.
    typedef typename If<IS_VOLATILE, volatile CType, CType>::Type Type;
};
#endif


                   // --------------------------------------
                   // struct MemberFunctionPointerTraits_Imp
                   // --------------------------------------

/// Implementation of `MemberFunctionPointerTraits`, containing the actual
/// traits types.  This primary template is instantiated when `t_PROTOTYPE`
/// does not match a pointer-to-member-function type.  In actual use,
/// `t_PROTOTYPE` and `t_TEST_PROTOTYPE` are the same, but specializations
/// treat `t_PROTOTYPE` as an opaque type and `t_TEST_PROTOTYPE` as a
/// pattern match.  This redundancy is needed to work around some old
/// compiler bugs.
template <class t_PROTOTYPE, class t_TEST_PROTOTYPE>
struct MemberFunctionPointerTraits_Imp {

    enum {
        IS_MEMBER_FUNCTION_PTR = 0
    };
};

// SPECIALIZATIONS
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES // $var-args=14

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only non-cv member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only volatile member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };

    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const volatile member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only non-cv `noexcept` member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const `noexcept` member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only volatile `noexcept` member functions, but some
/// older compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };

    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const volatile `noexcept` member functions, but
/// some older compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_BSLMF_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

#ifdef BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

/// Specialization to determine the traits of a pointer to member function
/// ref-qualified with `&`.  The workarounds for older compilers are not needed
/// because only more modern compilers support ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef t_TYPE                             ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef const t_TYPE                       ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to `noexcept` member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) &
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef t_TYPE                             ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const `noexcept`
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef const t_TYPE                       ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile `noexcept`
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// `noexcept` member function ref-qualified with `&`.  The workarounds for
/// older compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const volatile & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to member function
/// ref-qualified with `&&`.  The workarounds for older compilers are not
/// needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) &&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef t_TYPE                             ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef const t_TYPE                       ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to `noexcept` member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) &&
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef t_TYPE                             ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const `noexcept`
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef const t_TYPE                       ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile `noexcept`
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) volatile && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// `noexcept` member function ref-qualified with `&&`.  The workarounds for
/// older compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_BSLMF_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_BSLMF_RETURN (t_TYPE::*)(t_ARGS...) const volatile && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_BSLMF_RETURN                     ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

#endif  // BSLS_COMPILERFEATURES_SUPPORT_REF_QUALIFIERS

}  // close package namespace

#ifndef BDE_OPENSOURCE_PUBLICATION  // BACKWARD_COMPATIBILITY
// ============================================================================
//                           BACKWARD COMPATIBILITY
// ============================================================================

#ifdef bslmf_MemberFunctionPointerTraits
#undef bslmf_MemberFunctionPointerTraits
#endif
/// This alias is defined for backward compatibility.
#define bslmf_MemberFunctionPointerTraits bslmf::MemberFunctionPointerTraits

#ifdef bslmf_IsMemberFunctionPointer
#undef bslmf_IsMemberFunctionPointer
#endif
/// This alias is defined for backward compatibility.
#define bslmf_IsMemberFunctionPointer bslmf::IsMemberFunctionPointer

#ifdef bslmf_MemberFunctionPointerTraitsImp
#undef bslmf_MemberFunctionPointerTraitsImp
#endif
/// This alias is defined for backward compatibility.
#define bslmf_MemberFunctionPointerTraitsImp  \
        bslmf::MemberFunctionPointerTraits_Imp
#endif  // BDE_OPENSOURCE_PUBLICATION -- BACKWARD_COMPATIBILITY

}  // close enterprise namespace

#endif // End C++11 code

#endif

// ----------------------------------------------------------------------------
// Copyright 2019 Bloomberg Finance L.P.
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
