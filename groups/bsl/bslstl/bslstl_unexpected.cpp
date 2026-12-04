// bslstl_unexpected.cpp                                              -*-C++-*-
#include <bslstl_unexpected.h>

#include <bsls_ident.h>
BSLS_IDENT("$Id$ $CSID$")

// IMPLEMENTATION NOTES
// --------------------
///Storage
///- - - -
// `bsl::unexpected` derives from `Unexpected_Base`, which is specialized on
// whether `t_ERROR_TYPE` is allocator-aware.  The allocator-aware
// specialization stores the error in a `bslalg::ConstructorProxy`; the other
// stores a plain `t_ERROR_TYPE`, so that `bsl::unexpected` remains usable in a
// constant expression.  `get_allocator` and `allocator_type` are declared
// only in the allocator-aware specialization, so they are inherited exactly
// when they mean something.  That cannot be expressed portably on a member
// with no arguments to deduce from.
//
// `bslmf::UsesAllocatorArgT`, unlike `bslma::UsesBslmaAllocator`, is not
// inherited from a base.  Both traits are therefore declared on
// `bsl::unexpected` itself, with `BSLMF_NESTED_TRAIT_DECLARATION_IF`.
// Otherwise an allocator-aware container holding a `bsl::unexpected` would
// use a trailing-allocator constructor that does not exist.
//
// The converting constructors forward to the base's in-place constructors.
// The standard constrains them on constructibility and requires direct
// initialization, so an error type with an explicit constructor from the
// argument works, and the allocator-extended form builds no temporary error
// from the default allocator.
//
///Constraints
///- - - - - -
// As in `bslstl_expected`, the C++11 traits go through a
// `BSLSTL_UNEXPECTED_IS_*(..., DEFAULT)` macro family that yields `DEFAULT`
// in C++03, and the component-private macros are `#undef`ed at the end of the
// header.  In C++20 the copy, move, and in-place constructors carry
// `requires` clauses, so they are offered only when the error type supports
// them.  `BSLSTL_UNEXPECTED_ACCESS` elides `bslmf::MovableRefUtil::access`,
// which is not `constexpr`, from C++11, so the move operations stay
// `constexpr`.
//
// The comparison and `swap` free functions are function templates rather than
// hidden friends because a hidden friend would need a default template
// argument, which C++03 does not allow on a function template.  Being
// templates on a deduced parameter, they can carry their constraints in every
// language mode, and do.  Below C++11, though, the swappability trait does
// not exist and defaults to `true`, so `swap`'s constraint is carried but not
// checked there.  `bsl::expected`'s free `swap` is a hidden friend with no
// template parameter to deduce; see {bslstl_expected.cpp} for how it is
// constrained.
//
// `swap` uses the ADL idiom rather than `bslalg::SwapUtil::swap`, which is
// not `constexpr`.  `std::swap` is in `<algorithm>` before C++11 and in
// `<utility>` after.
//
// Both `swap` functions here require equal allocators, as `bsl::expected`'s
// do, for the reason {bslstl_expected.cpp} gives: three moves across unequal
// allocators would allocate, and `swap` could not keep its `noexcept`
// specification.  This is a choice, not a `bslstl` rule: `bsl::optional`'s
// free `swap` copies across unequal allocators instead.
//
///The name `bsl::unexpected`
///- - - - - - - - - - - - - -
// Before C++17 the standard library declares the C++98 function
// `std::unexpected`, the dynamic-exception-specification hook removed in
// C++17.  A class template cannot share its name with a function that a
// using-declaration put in the same namespace, so the `bsl` headers no longer
// declare `using std::unexpected;`.  `bsl::unexpected` always names this
// class template.  `bsl::unexpected_handler`, `bsl::set_unexpected`, and
// `bsl::get_unexpected` remain.
//
///C++03
///- - -
// The variadic in-place constructors are expanded by `sim_cpp11_features`
// into the generated `bslstl_unexpected_cpp03`, up to
// `BSLSTL_UNEXPECTED_VARIADIC_LIMIT` (10) arguments.  The move operations take
// a `bslmf::MovableRef`, and the forwarding constructors take
// `BSLS_COMPILERFEATURES_FORWARD_REF`, so a moved argument is moved and only
// a temporary is copied.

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
