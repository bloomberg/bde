// bslstl_badexpectedaccess.cpp                                       -*-C++-*-
#include <bslstl_badexpectedaccess.h>

#include <bsls_ident.h>
BSLS_IDENT("$Id$ $CSID$")

// IMPLEMENTATION NOTES
// --------------------
///Allocators
///- - - - - -
// `bad_expected_access<t_ERROR_TYPE>` holds its error in a
// `bslalg::ConstructorProxy` built with the *global* allocator rather than
// with the allocator of the `bsl::expected` that threw.  An exception object
// outlives the scope that created it by design, so binding it to a scoped
// allocator would risk the allocator being destroyed while the in-flight
// exception still refers to memory it supplied.
//
// A copy uses the global allocator current at the time.  A move keeps the
// original's allocator, stored in `d_allocator_p`, so the move never
// allocates and can be `noexcept` when the error's move is, even if the
// global allocator has changed since the exception was thrown.
//
// The standard's value constructor takes its error by value.  For an
// allocator-aware error that costs two copies: one into the parameter, with
// the default allocator, and one into the proxy, with the global allocator.
// So there are two value constructors instead, from `const t_ERROR_TYPE&`
// and from `bslmf::MovableRef<t_ERROR_TYPE>`.  Each copies or moves the error
// once, straight into the proxy, and the default allocator is not touched.
// The `MovableRef` overload lets a move-only error type work in every
// language mode.  Overload resolution prefers it for an rvalue, so every
// argument the by-value form accepts is still accepted.
//
///What the proxy costs
///- - - - - - - - - - -
// `bslalg::ConstructorProxy` is neither a literal type nor assignable.  So
// nothing in this component is `constexpr`, and `bad_expected_access` is
// never assignable, where the standard's assignment is defaulted.  Nothing
// needs to assign to a live exception object.  The differences tables record
// both.
//
// In C++20 the copy constructor requires a copy-constructible error, so
// `std::is_copy_constructible` reports a move-only error's exception as not
// copyable.  Before C++20 it is declared for every error type.
//
///C++03
///- - -
// The component has no variadic templates, so it needs no generated
// `_cpp03` component.  The move constructor takes a
// `bslmf::MovableRef<bad_expected_access>`, which is `T&&` from C++11.  The
// ref-qualified `error()` overloads need C++11; C++03 gets a `const` and a
// non-`const` overload, so `error()` on an rvalue returns an lvalue
// reference, as `bsl::optional::value` does.  The special members of
// `bad_expected_access<void>` are written out rather than defaulted, and the
// overrides of `std::exception`'s virtuals use
// `BSLS_EXCEPTION_VIRTUAL_NOTHROW`.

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
