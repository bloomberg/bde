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
//  is a member function pointer that `MemberFunctionPointerTraits` can
//  decompose
//
//@SEE_ALSO: bslmf_functionpointertraits, bslmf_ismemberfunctionpointer
//
//@DESCRIPTION: This component provides metafunctions for determining the
// traits of a member function pointer.  Two metafunctions are provided:
// `bslmf::IsMemberFunctionPointer` and `bslmf::MemberFunctionPointerTraits`.
// `bslmf::MemberFunctionPointerTraits` determines the traits of a member
// function pointer type, including the type of the object that it is a member
// of, its result type, and the list of its parameter types.
// `bslmf::IsMemberFunctionPointer` tests whether a given type is a member
// function pointer that `bslmf::MemberFunctionPointerTraits` can decompose.
// Note that C-style (varargs) ellipses are not supported by this component on
// any platform.  In order to support pre-C++11 compilers in a manageable way,
// only member functions having no more than 14 parameters are supported in
// C++03.  To identify all member function pointers without these
// restrictions, see {`bslmf_ismemberfunctionpointer`}.
//
///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Decomposing a Member Function Pointer Type
/// - - - - - - - - - - - - - - - - - - - - - - - - - - -
// Suppose we have a class having a few member functions:
// ```
// struct Widget {
//     int  size() const        { return 0; }
//     void resize(int, bool)   {}
// };
// ```
// We can use `bslmf::MemberFunctionPointerTraits` to determine the class,
// result, and parameter types of a pointer to one of these member functions.
// Note that `ClassType` has the cv-qualification of the member function:
// ```
// typedef bslmf::MemberFunctionPointerTraits<int (Widget::*)() const>
//                                                                 SizeTraits;
//
// assert(1 == SizeTraits::IS_MEMBER_FUNCTION_PTR);
// assert((bsl::is_same<int,              SizeTraits::ResultType  >::value));
// assert((bsl::is_same<const Widget,     SizeTraits::ClassType   >::value));
// assert((bsl::is_same<bslmf::TypeList0, SizeTraits::ArgumentList>::value));
//
// typedef bslmf::MemberFunctionPointerTraits<void (Widget::*)(int, bool)>
//                                                               ResizeTraits;
//
// assert(1 == ResizeTraits::IS_MEMBER_FUNCTION_PTR);
// assert((bsl::is_same<void,   ResizeTraits::ResultType>::value));
// assert((bsl::is_same<Widget, ResizeTraits::ClassType >::value));
// assert((bsl::is_same<bslmf::TypeList2<int, bool>,
//                      ResizeTraits::ArgumentList>::value));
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
// template <class t_TYPE>
// int numParametersImp(bsl::true_type)
// {
//     typedef bslmf::MemberFunctionPointerTraits<t_TYPE> Traits;
//     return Traits::ArgumentList::LENGTH;
// }
//
// template <class t_TYPE>
// int numParametersImp(bsl::false_type)
// {
//     return -1;
// }
//
// template <class t_TYPE>
// int numParameters(const t_TYPE&)
// {
//     return numParametersImp<t_TYPE>(
//                                  bslmf::IsMemberFunctionPointer<t_TYPE>());
// }
// ```
// Finally, we call `numParameters` with pointers to the member functions of
// `Widget`, and with an `int`:
// ```
// assert( 0 == numParameters(&Widget::size));
// assert( 2 == numParameters(&Widget::resize));
// assert(-1 == numParameters(42));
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
// Generated on Wed Dec 16 17:50:36 2026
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
/// type, and the list of its parameter types.  Otherwise, it provides only
/// `IS_MEMBER_FUNCTION_PTR`, with a value of 0.
template <class t_PROTOTYPE>
struct MemberFunctionPointerTraits
: MemberFunctionPointerTraits_Imp<
      typename bsl::remove_cv<t_PROTOTYPE>::type,
      typename bsl::remove_cv<t_PROTOTYPE>::type> {
};

                       // ==============================
                       // struct IsMemberFunctionPointer
                       // ==============================

/// This `struct` template derives from `bsl::true_type` if the specified
/// (template parameter) `t_PROTOTYPE` is a member function pointer type that
/// `MemberFunctionPointerTraits` can decompose, and from `bsl::false_type`
/// otherwise.
template <class t_PROTOTYPE>
struct IsMemberFunctionPointer
: bsl::integral_constant<
      bool,
      MemberFunctionPointerTraits<t_PROTOTYPE>::IS_MEMBER_FUNCTION_PTR> {
};

// ---- Anything below this line is implementation specific.  Do not use. ----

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
          class    t_RETURN,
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

    static NonCVTag test(t_RETURN (t_TYPE::*)(t_ARGS...));
    static ConstTag test(t_RETURN (t_TYPE::*)(t_ARGS...) const);
    static VolTag test(t_RETURN (t_TYPE::*)(t_ARGS...) volatile);
    static ConstVolTag test(
                               t_RETURN (t_TYPE::*)(t_ARGS...) const volatile);
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES &&                         \
    defined(BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES)
    static NonCVNoExceptTag test(
                                     t_RETURN (t_TYPE::*)(t_ARGS...) noexcept);
    static ConstNoExceptTag test(
                               t_RETURN (t_TYPE::*)(t_ARGS...) const noexcept);
    static VolNoExceptTag test(
                            t_RETURN (t_TYPE::*)(t_ARGS...) volatile noexcept);
    static ConstVolNoExceptTag test(t_RETURN (t_TYPE::*)(t_ARGS...)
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
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only volatile member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };

    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const volatile member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#endif

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only non-cv `noexcept` member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const `noexcept` member functions, but some older
/// compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only volatile `noexcept` member functions, but some
/// older compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };

    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of member functions.  A modern
/// compiler will match only const volatile `noexcept` member functions, but
/// some older compilers might match this to any member function.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef typename MemberFunctionPointerTraits_ClassType<t_PROTOTYPE,
                                                           t_RETURN,
                                                           t_TYPE,
                                                           t_ARGS...>::Type
                                               ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

#ifdef BSLS_COMPILERFEATURES_FULL_CPP11

/// Specialization to determine the traits of a pointer to member function
/// ref-qualified with `&`.  The workarounds for older compilers are not needed
/// because only more modern compilers support ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...)&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef t_TYPE                             ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef const t_TYPE                       ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 0
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to `noexcept` member
/// function ref-qualified with `&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...) &
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef t_TYPE                             ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const `noexcept`
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) const & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef const t_TYPE                       ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile `noexcept`
/// member function ref-qualified with `&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// `noexcept` member function ref-qualified with `&`.  The workarounds for
/// older compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) const volatile & noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 1,
        IS_RVALREF_QUALIFIED   = 0,
        IS_NOEXCEPT            = 1
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to member function
/// ref-qualified with `&&`.  The workarounds for older compilers are not
/// needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) &&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef t_TYPE                             ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef const t_TYPE                       ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...)
                                           const volatile&&> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 0
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

#ifdef BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

/// Specialization to determine the traits of a pointer to `noexcept` member
/// function ref-qualified with `&&`.  The workarounds for older compilers are
/// not needed because only more modern compilers support ref-qualified member
/// functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<t_PROTOTYPE,
                                       t_RETURN (t_TYPE::*)(t_ARGS...) &&
                                           noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef t_TYPE                             ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const `noexcept`
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) const && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef const t_TYPE                       ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to volatile `noexcept`
/// member function ref-qualified with `&&`.  The workarounds for older
/// compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) volatile && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef volatile t_TYPE                    ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};

/// Specialization to determine the traits of a pointer to const volatile
/// `noexcept` member function ref-qualified with `&&`.  The workarounds for
/// older compilers are not needed because only more modern compilers support
/// ref-qualified member functions.
template <class    t_PROTOTYPE,
          class    t_RETURN,
          class    t_TYPE,
          class... t_ARGS>
struct MemberFunctionPointerTraits_Imp<
    t_PROTOTYPE,
    t_RETURN (t_TYPE::*)(t_ARGS...) const volatile && noexcept> {

    enum {
        IS_MEMBER_FUNCTION_PTR = 1,
        IS_LVALREF_QUALIFIED   = 0,
        IS_RVALREF_QUALIFIED   = 1,
        IS_NOEXCEPT            = 1
    };
    typedef const volatile t_TYPE              ClassType;
    typedef t_RETURN                           ResultType;
    typedef typename TypeList<t_ARGS...>::Type ArgumentList;
};
#endif  // BSLS_COMPILERFEATURES_SUPPORT_NOEXCEPT_TYPES

#endif  // BSLS_COMPILERFEATURES_FULL_CPP11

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
