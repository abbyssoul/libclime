/*
*  Copyright 2026 Ivan Ryabov
*
*  Licensed under the Apache License, Version 2.0 (the "License");
*  you may not use this file except in compliance with the License.
*  You may obtain a copy of the License at
*
*      http://www.apache.org/licenses/LICENSE-2.0
*
*  Unless required by applicable law or agreed to in writing, software
*  distributed under the License is distributed on an "AS IS" BASIS,
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
*  See the License for the specific language governing permissions and
*  limitations under the License.
*/
/*******************************************************************************
 * libclime: Callback
 *	@file		clime/callback.hpp
 *	@brief		A callable stored in place, without memory allocation
 ******************************************************************************/
#pragma once
#ifndef CLIME_CALLBACK_HPP
#define CLIME_CALLBACK_HPP

#include <solace/assert.hpp>
#include <solace/utils.hpp>  // fwd

#include <concepts>
#include <cstddef>  // std::max_align_t
#include <new>  // placement new, std::launder
#include <type_traits>


namespace clime {

template <typename Signature, std::size_t Capacity = 4 * sizeof(void*)>
class Callback;

/**
 * A type-erased callable that is stored in place: constructing or copying a callback never allocates memory.
 *
 * The callable must be small (at most Capacity bytes), trivially copyable, and callable as const.
 * A lambda that captures by reference or captures pointers, a function pointer, and std::ref(object) all qualify.
 * A callable that owns resources does not compile: keep the resources outside and capture a reference instead.
 * A callable whose call changes it, such as a `mutable` lambda, does not compile either: a callback is copied
 * freely, so a change would only affect a copy. Wrap such an object with std::ref.
 *
 * Callbacks are trivially copyable, so they can be stored in arrays and returned by value.
 */
template <typename R, typename... Args, std::size_t Capacity>
class Callback<R(Args...), Capacity> {
public:

	/// Construct an empty callback. Calling it is a contract violation.
	constexpr Callback() noexcept = default;

	template <typename F>
		requires(!std::same_as<std::decay_t<F>, Callback> &&
				 std::is_invocable_r_v<R, std::decay_t<F> const&, Args...>)
	Callback(F&& f)  // NOLINT(runtime/explicit): a callable converts to a callback
		noexcept(std::is_nothrow_constructible_v<std::decay_t<F>, F>) {
		using Fn = std::decay_t<F>;
		static_assert(sizeof(Fn) <= Capacity,
					  "The callable is too large to store without allocation: capture by reference instead.");
		static_assert(alignof(Fn) <= alignof(std::max_align_t), "The callable is over-aligned.");
		static_assert(std::is_trivially_copyable_v<Fn> && std::is_trivially_destructible_v<Fn>,
					  "The callable must be trivially copyable: capture by reference or wrap it with std::ref.");

		::new (static_cast<void*>(_storage)) Fn(Solace::fwd<F>(f));
		_invoke = [](void const* storage, Args... args) -> R {
			return (*std::launder(static_cast<Fn const*>(storage)))(Solace::fwd<Args>(args)...);
		};
	}

	/// Check if the callback holds a callable.
	constexpr explicit operator bool() const noexcept { return _invoke != nullptr; }

	/// Invoke the callable. The callback must not be empty.
	R operator() (Args... args) const {
		Solace::assertTrue(_invoke != nullptr, "Callback: invoking an empty callback");

		return _invoke(&_storage, Solace::fwd<Args>(args)...);
	}

private:
	using Invoker = R (*)(void const*, Args...);

	alignas(std::max_align_t) unsigned char _storage[Capacity]{};
	Invoker _invoke{nullptr};
};

}  // End of namespace clime
#endif  // CLIME_CALLBACK_HPP
