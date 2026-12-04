// bslstl_expected.cpp                                                -*-C++-*-
#include <bslstl_expected.h>

#include <bsls_ident.h>
BSLS_IDENT("$Id$ $CSID$")

// IMPLEMENTATION NOTES
// --------------------
///Storage
///- - - -
// `bsl::expected` holds its alternatives in one of three storage layers,
// chosen by `Expected_BaseType`:
//
// * `Expected_Base<T, E, false>` holds an `Expected_Union` plus a flag.  It
//   serves a non-`void` value when neither type is allocator-aware, from
//   C++11 (`BSLSTL_EXPECTED_HAS_UNION_STORAGE`).  It exists so that such an
//   `expected` can be a literal type and have trivial special members, as
//   `std::expected` does.  C++03 has no unrestricted unions, so there the
//   generic layer serves every instantiation.
//
// * The generic `Expected_Base<T, E, t_USES_BSLMA>` holds a `bsl::variant`.
//   `bsl::variant` stores its alternatives in a `bsls::ObjectBuffer`, which is
//   not a literal type, so this layer is never `constexpr`.  An allocator
//   cannot be used during constant evaluation in any case.
//
// * `Expected_VoidBase<E, t_USES_BSLMA>` serves a `void` value.  It holds a
//   `bsl::optional<E>`, engaged in the error state.  An optional, not an `E`
//   plus a flag, lets `E` lack a default constructor and destroys the error
//   as soon as the object reaches the value state.  From C++17 a
//   non-allocator-aware `E` is held instead in `Expected_ErrorUnionStorage`,
//   an `Expected_Union<char, E>` plus a flag offering the same interface,
//   because `transform_error` must build its error directly from a call.
//
// Where neither type is allocator-aware, the `bsl::optional` or
// `bsl::variant` is wrapped in `Expected_AllocatorIgnoringStorage`.  Its
// allocator-extended constructors accept and ignore an allocator nothing can
// create.  They exist so that an explicit instantiation, which instantiates
// every member, compiles.
//
// `allocator_type` is inherited, from `Expected_AllocatorMember<bool>`, so it
// exists exactly when the instantiation is allocator-aware.  The
// allocator-extended members take `Expected_AllocType<bool>::type`, which is
// `bsl::allocator<>` when allocator-aware and otherwise a type no allocator
// converts to, so their signatures line up and they cannot be called.
//
///The union layer
///- - - - - - - -
// `Expected_Union` stores the declared, possibly cv-qualified, value type, so
// copies, moves, and `value_or` see the qualification.  Constant evaluation
// forbids beginning the lifetime of a `const` object in storage that held
// one.  So a value always begins its lifetime through
// `Expected_ConstructValue`, which ends the union's lifetime and builds a new
// `Expected_Union` in its place, as libc++'s `std::expected` does.
//
// `value_or` returns `remove_volatile<t_EXPECTED_TYPE>::type`, not
// `t_EXPECTED_TYPE` as the standard specifies.  A `volatile` return type is
// deprecated.  `const` is kept, and any non-`volatile` type is unchanged.
//
// The union declares defaulted copy and move operations.  Its destructors
// would otherwise suppress the move, and a trivially movable alternative
// whose copy is deleted would leave the union with neither.  Then
// `Expected_Base`'s defaulted move would be deleted, and `expected`'s move
// would fall through to the forwarding value constructor.  That constructor
// also rejects an `Expected_Base` argument, so it cannot stand in for a
// deleted special member.
//
// `std::construct_at` and `std::destroy_at` are the only spellings of storage
// initialization that work in constant evaluation, and they are C++20.
// `Expected_ConstructAt` and `Expected_DestroyAt` use them there and fall
// back to placement `new` and an explicit destructor call before.
// `Expected_AddressOf` uses `std::addressof`, which is `constexpr` from
// C++17, and `BSLS_UTIL_ADDRESSOF` before.  Neither plain `&`, which calls an
// overloaded `operator&`, nor `bsls::Util::addressOf`, which MSVC cannot
// evaluate at compile time, works in every case.
//
///Never valueless
///- - - - - - - -
// `std::expected` always holds a value or an error.  An assignment that
// changes the state, and `emplace` over an error, must therefore never leave
// the object holding neither.  `Expected_ReinitStrategy` picks one of three
// ways to replace the engaged alternative:
//
// * 0 -- the target is nothrow constructible from the arguments: build it in
//   place.
// * 1 -- the target is nothrow move constructible: build a temporary, then
//   move it in.
// * 2 -- neither: stash the current alternative, whose move the callers'
//   constraints guarantee cannot throw, and put it back on failure.
//
// Below C++11 `is_nothrow_constructible` does not exist, so strategy 0 is
// never used.  `bsl::is_nothrow_move_constructible` does exist, and picks
// between 1 and 2.  The branches are not all well-formed for every target, so
// the choice is tag dispatch; the C++17 code paths use `if constexpr`.
//
// The variant layer builds an allocator-aware alternative with its own
// allocator, through an allocator-extended constructor, which can throw where
// the plain one cannot: a `bsl::string` move copies across allocators.
// `Expected_VariantReinitStrategy` therefore never builds an allocator-aware
// target in place.  In C++03 a `bsl::variant` can still be emptied by a
// throwing copy during rollback; {Pre-C++20 Differences} says so.
//
// The standard offers assignment from a value or an `unexpected` when the
// new alternative is nothrow constructible from the argument.  For an
// allocator-aware target that check is not enough: the build goes through
// the allocator-extended constructor, so the variant layer stashes the
// current alternative instead, and if that one's move can throw too, a
// failed build cannot be rolled back.  The constraints therefore ask
// `Expected_IsNothrowBuild`, which is `false` for an allocator-aware target.
// Such an assignment then needs one of the two types to be nothrow move
// constructible, as `emplace` does.  Below C++11 the trait is `true`.
//
// `emplace` with an allocator-aware value type is not `noexcept`, unlike the
// standard's.  It builds the new value first, then commits.  It is offered
// only when that commit can be completed or undone without throwing
// (`Expected_CanCommitEmplace`): the value is nothrow move constructible, or
// the error is and the value is move assignable.
//
///Converting constructors
///- - - - - - - - - - - -
// The variant layer's converting constructors pick the alternative in
// `convertVariant`, with one `return` per state.  A conditional expression of
// two variant prvalues is not elided by MSVC, so it needed the variant's copy
// constructor, which is deleted when an alternative is move-only.  From C++17,
// returning a prvalue and initializing a member from a call are elided
// everywhere.  The converting constructors, and the monadic operations, read
// the source through `operator*`, not `value()`, whose throwing path would
// copy the error.
//
///Constraints in every language mode
///- - - - - - - - - - - - - - - - - -
// [expected]'s constraints are written with `is_constructible`,
// `is_assignable`, `is_swappable`, and the `is_nothrow_*` and `is_trivially_*`
// traits.  Each goes through a `BSLSTL_EXPECTED_IS_*(..., DEFAULT)` macro,
// which names the trait from C++11 and yields `DEFAULT`, "not enforced", in
// C++03, as `bslstl_optional` does.  Component-private macros are `#undef`ed
// at the end of the header, and the header fails to compile if one is defined
// before it defines it.
//
// Constraints on function templates use `enable_if` in the return type, not
// a defaulted parameter: that is the only form for `operator=` and for a
// parameter pack.  Constructor templates in C++03 cannot take a default
// template argument, so they take a trailing parameter of `enable_if` type
// with a default argument.
//
// The copy and move operations, and the members whose condition depends only
// on the class's own template parameters, are constrained with `requires`
// clauses in C++20 (`BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS`).  P0848 is
// the only way to make special members conditionally trivial without
// respecializing the storage; below C++20 they are declared unconditionally.
// The copy operations are defined as deleted when unavailable, as in the
// standard.  The move operations only drop out of overload resolution, so an
// rvalue of a copy-only alternative still copies.
//
// `&&` in an `enable_if` condition substitutes every operand, where a
// `requires` clause stops at the first false one.  Conditions that would form
// `void&` therefore live inside traits, such as `Expected_IsRefAssignable`.
//
// `bslmf::MovableRef<T>` is an alias for a dependent type, not for `T&&`, so
// an out-of-line definition spelled with it does not match a declaration
// spelled `T&&`.  The move special members keep `T&&` in C++20 and are split
// on `BSLSTL_EXPECTED_CONDITIONAL_SPECIAL_MEMBERS` to match.
// `BSLMF_MOVABLEREF_DEDUCE` is used wherever a template argument must be
// deduced through a `MovableRef`.  `BSLSTL_EXPECTED_ACCESS` elides
// `MovableRefUtil::access`, which is not `constexpr`, from C++11.
//
///`Expected_ExpNoSuchType`
///- - - - - - - - - - - -
// The trailing `enable_if` parameter of a C++03 constructor template has type
// `Expected_ExpNoSuchType` when the constraint holds.  That parameter is not
// part of the standard's signature, so a caller must not be able to supply
// it.  `Expected_ExpNoSuchType` therefore has only an explicit constructor
// from `int`: it accepts almost no argument, including an empty initializer
// list.
//
///Monadic operations
///- - - - - - - - - -
// From C++17 the four families deduce their return type through
// `std::invoke_result`.  `Expected_ValueRef` and `Expected_NoValueType` keep
// those expressions well-formed when the value is `void`.  Each overload is
// constrained, as [expected.object.monadic] requires, on constructing the
// alternative it carries onward (`Expected_Propagates`, a defaulted template
// parameter, so the failure is a substitution failure before deduction).
//
// `transform` and `transform_error` must initialize the result directly from
// the callable's prvalue: nothing is moved, and the result need not be
// movable.  `Expected_InvokeInto` passes an `Expected_InvokeTag` to a private
// constructor of the union layer, or of `Expected_ErrorUnionStorage`, whose
// member initializer is the `std::invoke` call itself.  A conversion helper
// will not do: a result type with a greedy constructor takes the helper as
// its argument, and the callable never runs.  The variant and optional
// layers of an allocator-aware result cannot be initialized from a call, so
// that result is moved into place once and must be movable.
//
// Before C++17 there is no `decltype` to deduce with.  Each operation returns
// the `expected` it was called on and requires the callable to return that,
// or the value or error type for the transforms, possibly cv- or
// reference-qualified.  The bodies live in free functions taking `self` as a
// forwarding reference, so the rvalue overloads move.  They are unconstrained
// there.
//
///How `swap` is constrained
///- - - - - - - - - - - - -
// [expected.object.swap] constrains both the member and the free `swap` on
// the value and error types being swappable and move constructible, and, for
// a non-`void` value type, on at least one of them being nothrow move
// constructible.  The last condition is what makes `swap` safe: exchanging an
// object holding a value with one holding an error stashes whichever
// alternative cannot throw when moved, and restores it if moving the other
// throws (`swapMixedImp`).  Both objects then keep their states, though the
// throwing move may already have changed its source; no rollback can undo
// that.  The variant layer follows the same steps rather than calling
// `bsl::variant::swap`, which can empty one operand.
//
// In C++20 both functions carry the constraint (`Expected_SwapConstraint`) as
// a `requires` clause.  A `requires` clause is allowed on a non-template
// member and on a non-template friend defined in its class.  MSVC 2022 is the
// exception: the clause on the friend crashes it (C1001 at the end of a
// translation unit).  Leaving that friend unconstrained fails too: its
// `noexcept` and body name the member, so it does not compile wherever it is
// instantiated for a type that cannot be swapped, as an explicit
// instantiation does.  So on MSVC
// (`BSLSTL_EXPECTED_SWAP_FRIEND_IS_TEMPLATE`) the friend is a function
// template whose one parameter is defaulted and never deduced, constrained
// with `enable_if` on `Expected_DeferredSwapConstraint`.  It is instantiated
// only when called, and still drops out of overload resolution.
//
// In C++11 through C++17, a non-template function cannot drop out of
// overload resolution, so the member checks the constraint with a static
// assertion, and the free `swap`, which calls it, inherits the check.  A call
// that violates the constraint fails to compile rather than SFINAE-failing,
// and `std::is_swappable` may answer `true`.  Below C++11 the traits needed
// to check the constraint do not exist, and it is not checked.
//
// `swap` uses the ADL idiom rather than `bslalg::SwapUtil::swap`, which is
// not `constexpr`; the standard requires a `constexpr` `swap`.
//
// `value()` throws with `bsl::as_const(error())`, qualified.  Unqualified,
// argument-dependent lookup would also find an `as_const` in the error
// type's namespace, and the call would be ambiguous.
//
///Swapping objects with unequal allocators is undefined
///- - - - - - - - - - - - - - - - - - - - - - - - - - -
// Both `swap` functions require `x` and `y` to have the same allocator, and
// say so.  The variant and `void` layers check it with `BSLS_ASSERT`, as
// `bsl::optional::swap` does, through `Expected_SameAllocator`, which is
// always `true` for a type with no allocator.
//
// The alternative -- degenerating to three moves, so that each object keeps
// its own allocator and the contents cross between them -- is what a
// non-allocator-aware `swap` does, and is not adopted here.
//
// Three moves across unequal allocators must allocate: the contents cannot be
// stolen, only copied into storage from the destination's own allocator.  That
// makes `swap` an allocating, and therefore throwing, operation even when both
// alternatives are nothrow-swappable, so it could no longer carry the
// `noexcept` specification the standard gives it.  A `swap` that is `noexcept`
// for equal allocators and throwing for unequal ones cannot be expressed: the
// specification is a property of the type, not of the pair of objects.
//
// The member `swap` of `bsl::variant` and `bsl::optional` likewise requires
// equal allocators.  Their free `swap` functions differ: `bsl::optional`'s
// copies across unequal allocators.  `bsl::expected`'s free `swap` does not,
// so that it can keep the member's `noexcept` specification; a caller who
// swaps across allocators has almost always made a mistake that is better
// caught than quietly made expensive.
//
///`constexpr`
///- - - - - -
// `constexpr` is spelled `BSLS_KEYWORD_CONSTEXPR_CPP14`: in C++11 it implies
// `const` and allows a single `return`.  Destructors, and members that
// contain a `try` block or call `std::construct_at`, use
// `BSLS_KEYWORD_CONSTEXPR_CPP20`.  A non-allocator-aware `expected` is usable
// in constant expressions only from C++20.  Exceptions go through
// `BSLS_TRY`, `BSLS_CATCH`, `BSLS_THROW`, and `BSLS_RETHROW`, so the header
// compiles with exceptions disabled.
//
///C++03
///- - -
// Variadic templates are expanded by `sim_cpp11_features` into the generated
// `bslstl_expected_cpp03`, up to `BSLSTL_EXPECTED_VARIADIC_LIMIT` (10)
// arguments.  The tool names each region's limit with a letter, so a header
// may have at most 26 regions; neighboring constructs share regions.  A
// `#if` in a base-clause must not open the class body in each branch, or the
// tool's brace matching runs past the class.
//
///`make_unexpected_error`
///- - - - - - - - - - - -
// Converting a `bsl::unexpected` into a `bsl::expected` always uses the
// unextended converting constructor, which uses the default allocator, so a
// caller's allocator cannot reach the error that way.
// `make_unexpected_error` builds the `expected` directly through the
// allocator-extended `unexpect_t` constructor.  With an explicit error type,
// a separate overload builds the error from the argument directly, with no
// temporary error from the default allocator; it steps aside only for a
// non-`const` rvalue of the error type itself, which the deducing overload
// binds.  `Expected_DecayedError` strips `bslmf::MovableRef` in C++03 and
// decays a string literal to `const char *`.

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
