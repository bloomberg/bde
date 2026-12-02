// bslmf_util.t.cpp                                                   -*-C++-*-
#include <bslmf_util.h>

#include <bslmf_isconst.h>
#include <bslmf_islvaluereference.h>
#include <bslmf_issame.h>
#include <bslmf_isvolatile.h>
#include <bslmf_movableref.h>
#include <bslmf_removeconst.h>
#include <bslmf_removereference.h>

#include <bsls_bsltestutil.h>
#include <bsls_compilerfeatures.h>
#include <bsls_nameof.h>
#include <bsls_objectbuffer.h>

#include <stdio.h>   // `printf`, `puts`
#include <stdlib.h>  // `atoi`

#include <new>             // required to support use of "placement new"
#include <utility>         // `std::forward`, `std::move`

using namespace BloombergLP;

//=============================================================================
//                             TEST PLAN
//-----------------------------------------------------------------------------
// `bslmf::Util` is a utility class, where each function will be tested in a
// separate test case.  Any significant test machinery will be tested before
// any function whose test case relies upon it.
//-----------------------------------------------------------------------------
// CLASS METHODS
// [ ] add_rvalue_reference_t<T> declval();                    // C++11
// [ ] add_lvalue_reference<T>::type declval();                // C++03
// [ ] T&& forward(remove_reference_t<T>& t);                  // C++11
// [ ] T&& forward(remove_reference_t<T>&& t);                 // C++11
// [ ] const T& forward(const T& t);                           // C++03
// [ ] MovableRef<T> forward(MovableRef<T> t);                 // C++03
// [2] forward_like<MODEL>(T&& t);                             // C++11
// [2] forward_like<MODEL>(T& t);                              // C++03
// [2] forward_like<MODEL>(MovableRef<T> t);                   // C++03
// [ ] T&& forwardAsReference(remove_reference_t<T>& t);       // C++11
// [ ] T&& forwardAsReference(remove_reference_t<T>&& t);      // C++11
// [ ] const T& forwardAsReference(const T& t);                // C++03
// [ ] const T& forwardAsReference(MovableRef<T> t);           // C++03
// [ ] remove_reference_t<T>&& moveIfSupported(T&& t);         // C++11
// [ ] remove_reference<T>::type& moveIfSupported(T& t);       // C++03
//-----------------------------------------------------------------------------
// [1] BREATHING TEST
// [3] USAGE EXAMPLE 1
// [4] USAGE EXAMPLE 2
// [5] USAGE EXAMPLE 3
//-----------------------------------------------------------------------------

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
//                  GLOBAL HELPER FUNCTIONS FOR TESTING
//-----------------------------------------------------------------------------

#if !BSLS_COMPILERFEATURES_FULL_CPP11
#   define BSLMF_UTIL_FORWARD_REF(T) const T&
#   define BSLMF_UTIL_FORWARD(T,V) \
        ::BloombergLP::bslmf::Util::forward(V)
#else
#   define BSLMF_UTIL_FORWARD_REF(T) T&&
#   define BSLMF_UTIL_FORWARD(T,V) std::forward<T>(V)
#endif

struct CUtil {
#if !BSLS_COMPILERFEATURES_SIMULATE_CPP11_FEATURES // $var-args=2
    template <class TARGET, class ...Args>
    static void construct(TARGET *address, Args&&...args)
    {
      new (address) TARGET(bslmf::Util::forward<Args>(args)...);
    }
#else
    template <class TARGET, class Arg1>
    static void construct(TARGET *address, BSLMF_UTIL_FORWARD_REF(Arg1) a1)
    {
      new (address) TARGET(BSLMF_UTIL_FORWARD(Arg1,a1));
    }
    template <class TARGET, class Arg1, class Arg2>
    static void construct(TARGET *address,
                          BSLMF_UTIL_FORWARD_REF(Arg1) a1,
                          BSLMF_UTIL_FORWARD_REF(Arg2) a2)
    {
      new (address) TARGET(BSLMF_UTIL_FORWARD(Arg1,a1),
                           BSLMF_UTIL_FORWARD(Arg2,a2));
    }
#endif
};

namespace {

enum ParameterTypes {
    e_CONST_LVALUE_REF                     = 0,
    e_RVALUE_REF                           = 1,
    e_CONST_RVALUE_REF                     = 2,
    e_NONE                                 = 3
};

class Obj {
    // DATA
    ParameterTypes d_type;

  public:
    // CREATORS
    Obj()
    : d_type(e_NONE)
    {
    }

    Obj(int)
    : d_type(e_NONE)
    {
    }

    Obj(const Obj&)
    : d_type(e_CONST_LVALUE_REF)
    {
    }
#if BSLS_COMPILERFEATURES_FULL_CPP11
    Obj(Obj&&)
    : d_type(e_RVALUE_REF)
    {
    }
#else
    Obj(bslmf::MovableRef<Obj>)
    : d_type(e_RVALUE_REF)
    {
    }
#endif

    // ACCESSORS
    ParameterTypes type() const
    {
        return d_type;
    }
};

//=============================================================================
//                            TEST DRIVER TEMPLATE
//-----------------------------------------------------------------------------

/// This `struct` provides a namespace for testing the `bslmf::Util` functions
/// parameterized with the (template parameter) unqualified non-reference
/// `t_TYPE`.
template <class t_TYPE>
struct TestDriver {

  private:
    // PRIVATE CLASS METHODS

    /// Verify the correctness of the `forward_like` for a single case when
    /// it is parameterized by the (template parameter) `t_MODEL` type and an
    /// object of the (template parameter) `t_ARG` type is passed.  Verify
    /// that the address of the specified `result` (the value returned by the
    /// `forward_like`) is equal to the specified `expectedAddress`.  Note
    /// that the `t_MODEL` is the first template argument of the invoked
    /// `forward_like`, the `t_ARG` is the second one that deduced from the
    /// type of the passed argument and the (template parameter) `t_RESULT`
    /// is the type deduced from the returned value.
#if BSLS_COMPILERFEATURES_FULL_CPP11
    template <class t_MODEL, class t_ARG, class t_RESULT>
    static void testSingleCase(const volatile void *expectedAddress,
                               t_RESULT&&           result);
#else
    template <class t_MODEL, class t_ARG, class t_RESULT>
    static void testSingleCase(const volatile void *expectedAddress,
                               t_RESULT&            result);

    template <class t_MODEL, class t_ARG, class t_RESULT>
    static void testSingleCase(const volatile void         *expectedAddress,
                               bslmf::MovableRef<t_RESULT>  result);
#endif

    /// Verify the correctness of the `forward_like` for a single (template
    /// parameter) `t_MODEL` type.  Note that the `t_MODEL` is the first
    /// template argument of the `forward_like`.
    template <class t_MODEL>
    static void testSingleModelType();

  public:
    // TEST CASES

    /// Test `forward_like` function.
    static void testCase2();
};

                               // -----------------
                               // struct TestDriver
                               // -----------------

// PRIVATE CLASS METHODS
#if BSLS_COMPILERFEATURES_FULL_CPP11
template <class t_TYPE>
template <class t_MODEL, class t_ARG, class t_RESULT>
void TestDriver<t_TYPE>::testSingleCase(const volatile void *expectedAddress,
                                        t_RESULT&&           result)
{
    using bsls::NameOf;

    using UnRefModelType   = bsl::remove_reference_t<t_MODEL>;
    using UnRefArgType     = bsl::remove_reference_t<t_ARG>;
    using UnRefResultType  = bsl::remove_reference_t<t_RESULT>;

    using UnCRefArgType    = bsl::remove_const_t<UnRefArgType>;
    using UnCRefResultType = bsl::remove_const_t<UnRefResultType>;

    // Check that the reference, returned by the `forward_like` points to the
    // same object that has been passed as a parameter to this function.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedAddress == &result);

    // Check the identity of the stripped types.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnCRefArgType>(), NameOf<UnCRefResultType>(),
            (bsl::is_same<UnCRefArgType, UnCRefResultType>::value));

    bool expectedConst     = bsl::is_const<UnRefModelType>::value ||
                             bsl::is_const<UnRefArgType>::value;
    bool expectedLvalueRef =
                      bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value;
    bool expectedVolatile  = bsl::is_volatile<UnRefArgType>::value;

    // Check if lvalue reference-ness has been added.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedLvalueRef == bsl::is_lvalue_reference<t_RESULT>::value);

    // Check if constancy has been added.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnRefResultType>(), expectedConst,
            expectedConst == bsl::is_const<UnRefResultType>::value);

    // Check if volatile-ness has been preserved.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnRefResultType>(), expectedVolatile,
            expectedVolatile == bsl::is_volatile<UnRefResultType>::value);
}
#else
template <class t_TYPE>
template <class t_MODEL, class t_ARG, class t_RESULT>
void TestDriver<t_TYPE>::testSingleCase(const volatile void *expectedAddress,
                                        t_RESULT&            result)
{
    using bsls::NameOf;

    typedef typename bslmf::MovableRefUtil::RemoveReference<t_MODEL>::type
                                                              UnRefModelType;
    typedef typename bslmf::MovableRefUtil::RemoveReference<t_ARG>::type
                                                              UnRefArgType;
    typedef typename bslmf::MovableRefUtil::RemoveReference<t_RESULT>::type
                                                              UnRefResultType;

    typedef typename bsl::remove_const<UnRefArgType>::type    UnCRefArgType;
    typedef typename bsl::remove_const<UnRefResultType>::type UnCRefResultType;

    // Check that the reference, returned by the `forward_like` points to the
    // same object that has been passed as a parameter to this function.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedAddress == &result);

    // Check the identity of the stripped types.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnCRefArgType>(), NameOf<UnCRefResultType>(),
            (bsl::is_same<UnCRefArgType, UnCRefResultType>::value));

    bool expectedConst     = bsl::is_const<UnRefModelType>::value ||
                             bsl::is_const<UnRefArgType>::value;
    bool expectedLvalueRef =
                      bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value;
    bool expectedVolatile  = bsl::is_volatile<UnRefArgType>::value;

    // Check if lvalue reference-ness has not been added by mistake.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            true == expectedLvalueRef);

    // Check if constancy has been added.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedConst == bsl::is_const<t_RESULT>::value);

    // Check if volatile-ness has been preserved.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnRefResultType>(), expectedVolatile,
            expectedVolatile == bsl::is_volatile<UnRefResultType>::value);
}

template <class t_TYPE>
template <class t_MODEL, class t_ARG, class t_RESULT>
void TestDriver<t_TYPE>::testSingleCase(
                                  const volatile void         *expectedAddress,
                                  bslmf::MovableRef<t_RESULT>  result)
{
    using bsls::NameOf;

    typedef typename bslmf::MovableRefUtil::RemoveReference<t_MODEL>::type
                                                              UnRefModelType;
    typedef typename bslmf::MovableRefUtil::RemoveReference<t_ARG>::type
                                                              UnRefArgType;
    typedef typename bslmf::MovableRefUtil::RemoveReference<t_RESULT>::type
                                                              UnRefResultType;

    typedef typename bsl::remove_const<UnRefArgType>::type    UnCRefArgType;
    typedef typename bsl::remove_const<UnRefResultType>::type UnCRefResultType;

    // Check that the reference, returned by the `forward_like` points to the
    // same object that has been passed as a parameter to this function.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedAddress == &static_cast<t_RESULT&>(result));

    // Check the identity of the stripped types.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnCRefArgType>(), NameOf<UnCRefResultType>(),
            (bsl::is_same<UnCRefArgType, UnCRefResultType>::value));

    bool expectedConst     = bsl::is_const<UnRefModelType>::value ||
                             bsl::is_const<UnRefArgType>::value;
    bool expectedLvalueRef =
                      bslmf::MovableRefUtil::IsLvalueReference<t_MODEL>::value;
    bool expectedVolatile  = bsl::is_volatile<UnRefArgType>::value;

    // Check if lvalue reference-ness has not been expected.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            false == expectedLvalueRef);

    // Check if constancy has been added.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            expectedConst == bsl::is_const<t_RESULT>::value);

    // Check if volatile-ness has been preserved.

    ASSERTV(NameOf<t_MODEL>(), NameOf<t_ARG>(), NameOf<t_RESULT>(),
            NameOf<UnRefResultType>(), expectedVolatile,
            expectedVolatile == bsl::is_volatile<UnRefResultType>::value);
}
#endif  // BSLS_COMPILERFEATURES_FULL_CPP11

template <class t_TYPE>
template <class t_MODEL>
void TestDriver<t_TYPE>::testSingleModelType()
{
    typedef bslmf::Util                     U;
#if !BSLS_COMPILERFEATURES_FULL_CPP11
    typedef bslmf::MovableRefUtil           MU;
    typedef bslmf::MovableRef<t_TYPE>       MovableRef;
    typedef bslmf::MovableRef<const t_TYPE> MovableRefConst;
#endif

    // Force value-initialization so that trivial types are not read while
    // uninitialized.

    t_TYPE obj = t_TYPE();

    testSingleCase<t_MODEL, t_TYPE>(&obj, U::forward_like<t_MODEL>(obj));

    testSingleCase<t_MODEL, t_TYPE&>(
                          &obj,
                          U::forward_like<t_MODEL>(static_cast<t_TYPE&>(obj)));

    testSingleCase<t_MODEL, const t_TYPE>(
                    &obj,
                    U::forward_like<t_MODEL>(static_cast<const t_TYPE&>(obj)));

    testSingleCase<t_MODEL, const t_TYPE&>(
                    &obj,
                    U::forward_like<t_MODEL>(static_cast<const t_TYPE&>(obj)));

#if BSLS_COMPILERFEATURES_FULL_CPP11
    testSingleCase<t_MODEL, t_TYPE&&>(
                                     &obj,
                                     U::forward_like<t_MODEL>(std::move(obj)));

    testSingleCase<t_MODEL, const t_TYPE&&>(
         &obj,
         U::forward_like<t_MODEL>(std::move(static_cast<const t_TYPE&>(obj))));
#else
    testSingleCase<t_MODEL, MovableRef>(
                                      &obj,
                                      U::forward_like<t_MODEL>(MU::move(obj)));

    testSingleCase<t_MODEL, MovableRefConst>(
          &obj,
          U::forward_like<t_MODEL>(MU::move(static_cast<const t_TYPE&>(obj))));
#endif

    testSingleCase<t_MODEL, volatile t_TYPE>(
                 &obj,
                 U::forward_like<t_MODEL>(static_cast<volatile t_TYPE&>(obj)));

    testSingleCase<t_MODEL, const volatile t_TYPE>(
           &obj,
           U::forward_like<t_MODEL>(static_cast<const volatile t_TYPE&>(obj)));

    testSingleCase<t_MODEL, volatile t_TYPE&>(
                 &obj,
                 U::forward_like<t_MODEL>(static_cast<volatile t_TYPE&>(obj)));

    testSingleCase<t_MODEL, const volatile t_TYPE&>(
           &obj,
           U::forward_like<t_MODEL>(static_cast<const volatile t_TYPE&>(obj)));
}

// TEST CASES
template <class t_TYPE>
void TestDriver<t_TYPE>::testCase2()
{
    testSingleModelType<                        t_TYPE  >();
    testSingleModelType<                        t_TYPE& >();
    testSingleModelType<                  const t_TYPE  >();
    testSingleModelType<                  const t_TYPE& >();
    testSingleModelType<                        t_TYPE *>();
    testSingleModelType<                  const t_TYPE *>();
#if BSLS_COMPILERFEATURES_FULL_CPP11
    testSingleModelType<                        t_TYPE&&>();
    testSingleModelType<                  const t_TYPE&&>();
#else
    testSingleModelType<bslmf::MovableRef<      t_TYPE> >();
    testSingleModelType<bslmf::MovableRef<const t_TYPE> >();
#endif
    testSingleModelType<         volatile       t_TYPE  >();
    testSingleModelType<         volatile       t_TYPE& >();
    testSingleModelType<         volatile const t_TYPE  >();
    testSingleModelType<         volatile const t_TYPE& >();
}

}  // close unnamed namespace

//=============================================================================
//                              USAGE EXAMPLE
//-----------------------------------------------------------------------------

///Usage
///-----
// This section illustrates intended use of this component.
//
///Example 1: Using `bslmf::Util::forward`
///---------------------------------------
// Clients should generally not use `bslmf::Util::forward` directly; instead it
// should be used via `BSLS_COMPILERFEATURES_FORWARD` in conjunction with
// `BSLS_COMPILERFEATURES_FORWARD_REF`.  Here we show a simple factory type
// using `BSLS_COMPILERFEATURES_FORWARD`:
// ```
    template <class RESULT_TYPE>
    struct Factory {
//
        template <class ARG_TYPE>
        RESULT_TYPE create(BSLS_COMPILERFEATURES_FORWARD_REF(ARG_TYPE) arg) {
            return RESULT_TYPE(BSLS_COMPILERFEATURES_FORWARD(ARG_TYPE, arg));
        }
    };
// ```
// Notice that `bslmf::Util::forward` is only used in conjunction with
// `BSLS_COMPILERFEATURES_FORWARD_REF` because, in the example above, if the
// `create` function's parameter type were `ARG_TYPE&&` then it would be a
// C++11-only(!) forwarding reference, and we would simply use the standard
// `std::forward`.  Alternatively, if the parameter type were
// `MovableRef<ARG_TYPE>` then `arg` would *not* be a forwarding reference to
// be forwarded (certainly not in C++03).
//
///Example 2: Using `bslmf::Util::forwardAsReference`
///--------------------------------------------------
// Suppose we have a class `S` that has a copy constructor and, if compiling
// with C++11 or later, a move constructor.  We want to construct an `S` with
// the move constructor where it exists, and with the copy constructor
// otherwise.
//
// First we define `S` and a function, `doThat2`, that uses
// `bslmf::Util::forwardAsReference` to pass its `MovableRef<S>` argument to a
// function taking `S` by value:
// ```
    struct S {
        S();
        S(const S&);
    #if BSLS_COMPILERFEATURES_FULL_CPP11
        S(S&&);
    #endif
    };

    S::S() {}

    S::S(const S&)
    {
        printf("S copy c'tor\n");
    }

    #if BSLS_COMPILERFEATURES_FULL_CPP11
    S::S(S&&)
    {
        printf("S move c'tor\n");
    }
    #endif

    void doThis2(S s)
    {
        // ...
        (void)s;
    }

    void doThat2(bslmf::MovableRef<S> value)
    {
        doThis2(bslmf::Util::forwardAsReference<S>(value));
    }
// ```
//
///Example 3: Using `bslmf::Util::moveIfSupported`
///-----------------------------------------------
// Suppose we have a function, `doSomething`, that takes a non-`const` lvalue
// reference to the class `S` from Example 2 and, if compiling with C++11 or
// later, has an overload taking an rvalue reference.
//
// First we define `doSomething` and a function, `doSomethingElse`, that uses
// `bslmf::Util::moveIfSupported` to pass its by-value parameter to it:
// ```
    void doSomething(S&)
    {
        printf("doSomething with an lvalue reference\n");
    }

    #if BSLS_COMPILERFEATURES_FULL_CPP11
    void doSomething(S&&)
    {
        printf("doSomething with an rvalue reference\n");
    }
    #endif

    void doSomethingElse(S value)
    {
        doSomething(bslmf::Util::moveIfSupported(value));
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
      case 5: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE 3
        //
        // Concerns:
        // 1. Usage example 3 in the component header file compiles, links,
        //    and runs as shown, giving the output it is represented as
        //    giving.
        //
        // Plan:
        // 1. Incorporate usage example 3 from the header into the test
        //    driver, removing leading comment characters.  (C-1)
        //
        // Testing:
        //   USAGE EXAMPLE 3
        // --------------------------------------------------------------------

        if (verbose) puts("\nUSAGE EXAMPLE 3"
                          "\n===============");

// Then, in `main`, we pass an `S` object to `doSomethingElse`:
// ```
{
    S s;

    doSomethingElse(s);
}
// ```
// The output in C++03 is:
// ```
// S copy c'tor
// doSomething with an lvalue reference
// ```
// and in C++11 is:
// ```
// S copy c'tor
// doSomething with an rvalue reference
// ```
      } break;
      case 4: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE 2
        //
        // Concerns:
        // 1. Usage example 2 in the component header file compiles, links,
        //    and runs as shown, giving the output it is represented as
        //    giving.
        //
        // Plan:
        // 1. Incorporate usage example 2 from the header into the test
        //    driver, removing leading comment characters.  (C-1)
        //
        // Testing:
        //   USAGE EXAMPLE 2
        // --------------------------------------------------------------------

        if (verbose) puts("\nUSAGE EXAMPLE 2"
                          "\n===============");

// Then, in `main`, we pass an `S` object to `doThat2`:
// ```
{
    S s;

    doThat2(bslmf::MovableRefUtil::move(s));
}
// ```
// The output in C++03 is:
// ```
// S copy c'tor
// ```
// and in C++11 is:
// ```
// S move c'tor
// ```
      } break;
      case 3: {
        // --------------------------------------------------------------------
        // USAGE EXAMPLE 1
        //
        // Concerns:
        // 1. Usage example 1 in the component header file compiles as shown.
        //
        // 2. `Factory::create`, which usage example 1 defines but does not
        //    invoke, forwards its argument via `BSLS_COMPILERFEATURES_FORWARD`
        //    to construct its result.
        //
        // Plan:
        // 1. Incorporate usage example 1 from the header into the test
        //    driver, removing leading comment characters.  (C-1)
        //
        // 2. Invoke `Factory::create` and verify its result, which also
        //    compiles the use of `BSLS_COMPILERFEATURES_FORWARD` that usage
        //    example 1 demonstrates.  (C-2)
        //
        // Testing:
        //   USAGE EXAMPLE 1
        // --------------------------------------------------------------------

        if (verbose) puts("\nUSAGE EXAMPLE 1"
                          "\n===============");

        Factory<double> factory;

        ASSERT(5.0 == factory.create(5));
      } break;
      case 2: {
        // --------------------------------------------------------------------
        // TESTING `forward_like`
        //   `forward_like<MODEL>(t)` returns a reference to `t` whose value
        //   category is taken from the explicitly specified `MODEL` type.
        //   The result is an lvalue if `MODEL` is an lvalue reference, and an
        //   rvalue (a `bslmf::MovableRef` in C++03) otherwise.  The result is
        //   `const`-qualified if either `t` or `MODEL` is.
        //
        // Concerns:
        // 1. `forward_like` accepts arguments of any object type, of any
        //    cv-qualification, and of either value category.
        //
        // 2. The result of `forward_like` has the expected type, and its
        //    address is the address of the argument.
        //
        // 3. A `volatile` qualifier on `MODEL` is ignored, while one on the
        //    argument is retained in the result.
        //
        // Plan:
        // 1. For several object types, invoke `forward_like` with `MODEL`
        //    types that are plain, lvalue reference, rvalue reference (or
        //    `MovableRef` in C++03), `const`, `volatile`, and pointer types,
        //    passing cv-qualified lvalue and rvalue arguments, and verify
        //    that:
        //    - the result refers to the argument (by comparing addresses)
        //    - the result type, stripped of references and cv-qualifiers, is
        //      the similarly stripped argument type
        //    - the result is `const` if and only if `MODEL` or the argument is
        //      `const`
        //    - the result is `volatile` if and only if the argument is
        //      `volatile`
        //    - the result is an lvalue reference if and only if `MODEL` is an
        //      lvalue reference  (C-1..3)
        //
        // Testing:
        //   forward_like<MODEL>(T&& t);                             // C++11
        //   forward_like<MODEL>(T& t);                              // C++03
        //   forward_like<MODEL>(MovableRef<T> t);                   // C++03
        // --------------------------------------------------------------------

        if (verbose) puts("\nTESTING `forward_like`"
                          "\n======================");

        TestDriver<int   >::testCase2();
        TestDriver<int  *>::testCase2();
        TestDriver<int **>::testCase2();
        TestDriver<Obj   >::testCase2();
        TestDriver<Obj  *>::testCase2();
        TestDriver<Obj **>::testCase2();

      } break;
      case 1: {
        // --------------------------------------------------------------------
        // BREATHING TEST
        //   This test exercises basic functionality but *tests* *nothing*.
        //
        // Concerns:
        // 1. That the functions exist with the documented signatures.
        // 2. That the basic functionality works as documented.
        //
        // Plan:
        // 1. Exercise each function in turn and devise an elementary test
        //    sequence to ensure that the basic functionality is as documented.
        //
        // Testing:
        //   BREATHING TEST
        // --------------------------------------------------------------------

        if (verbose) puts("\nBREATHING TEST"
                          "\n==============");

        if (verbose) puts("\tTest Util::forward");
        {
            Obj        mA;
            const Obj& A = mA;
            ASSERT(e_NONE == A.type());

            bsls::ObjectBuffer<Obj> buf;
            Obj&                    mX = buf.object();
            const Obj&              X  = mX;

            CUtil::construct(buf.address(), A);
            ASSERT(e_CONST_LVALUE_REF == X.type());

            CUtil::construct(buf.address(), mA);
            ASSERT(e_CONST_LVALUE_REF == X.type());

            CUtil::construct(buf.address(), bslmf::MovableRefUtil::move(mA));
            ASSERT(e_RVALUE_REF == X.type());
        }

        if (verbose) puts("\tTest Util::declval");
        {
            ASSERT(sizeof(ParameterTypes) ==
                   sizeof(bslmf::Util::declval<Obj>().type()));
        }

        if (verbose) puts("\tTest Util::forwardAsReference");
        {
            Obj        mA;
            const Obj& A = mA;
            ASSERT(e_NONE == A.type());

            bsls::ObjectBuffer<Obj> buf;
            Obj&                    mX = buf.object();
            const Obj&              X  = mX;

            CUtil::construct(buf.address(),
                             bslmf::Util::forwardAsReference<Obj>(mA));

#if BSLS_COMPILERFEATURES_FULL_CPP11
            ASSERT(e_RVALUE_REF == X.type());
#else
            ASSERT(e_CONST_LVALUE_REF  == X.type());
#endif

            CUtil::construct(buf.address(),
                             bslmf::Util::forwardAsReference<Obj>(
                                 bslmf::MovableRefUtil::move(mA)));

#if BSLS_COMPILERFEATURES_FULL_CPP11
            ASSERT(e_RVALUE_REF == X.type());
#else
            ASSERT(e_CONST_LVALUE_REF  == X.type());
#endif
        }

        if (verbose) puts("\tTest Util::moveIfSupported");
        {
            Obj movedFrom;
            Obj movedTo(bslmf::Util::moveIfSupported(movedFrom));

#if BSLS_COMPILERFEATURES_FULL_CPP11
            ASSERT(e_RVALUE_REF == movedTo.type());
#else
            ASSERT(e_CONST_LVALUE_REF  == movedTo.type());
#endif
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
// Copyright 2016 Bloomberg Finance L.P.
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
