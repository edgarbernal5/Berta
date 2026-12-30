/*
* MIT License
* 
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_ASSERT_HEADER
#define BT_ASSERT_HEADER

#include "Berta/Core/Log.h"

#include <cstdlib>

#if BT_PLATFORM_WINDOWS
	#if defined(_MSC_VER)
		#include <intrin.h>
		#define BT_DEBUG_BREAK __debugbreak()
	#else
		#define BT_DEBUG_BREAK __builtin_debugtrap()
	#endif
#elif defined(__clang__)
	#define BT_DEBUG_BREAK __builtin_debugtrap()
#else
	#include <csignal>
	#define BT_DEBUG_BREAK ::std::raise(SIGTRAP)
#endif

namespace Berta
{
	enum class AssertAction : uint8_t
	{
		Break = 0,
		Continue,
		IgnoreAlways,
		Abort
	};

	using AssertHandlerFn = AssertAction(*)(
		const std::source_location& loc,
		std::string_view expression,
		std::string_view message);

	namespace Assert
	{
		// Hook opcional para Editor/Berta (Engine nunca depende de Berta)
		void SetHandler(AssertHandlerFn handler) noexcept;
		void ClearIgnored() noexcept;

		[[nodiscard]] AssertAction ReportFailureV(
			const std::source_location& loc,
			std::string_view expression,
			std::string_view fmt,
			std::format_args args) noexcept;

		[[nodiscard]] inline AssertAction ReportFailure(
			const std::source_location& loc,
			std::string_view expression) noexcept
		{
			return ReportFailureV(loc, expression, {}, std::make_format_args());
		}

		template<typename... Args>
		[[nodiscard]] inline AssertAction ReportFailure(
			const std::source_location& loc,
			std::string_view expression,
			std::format_string<Args...> fmt,
			Args&&... args) noexcept
		{
			// args... son lvalues aquí: requerido por std::make_format_args en C++20
			return ReportFailureV(loc, expression, fmt.get(), std::make_format_args(args...));
		}
	}
}

#define BT_ASSERT_DISPATCH(exprStr, ...)                                        \
	do {                                                                        \
		const ::Berta::AssertAction brAssertAction_ =                           \
			::Berta::Assert::ReportFailure(                                     \
				::std::source_location::current(),                              \
				exprStr __VA_OPT__(,) __VA_ARGS__);                             \
		if (brAssertAction_ == ::Berta::AssertAction::Abort) {                  \
			::std::abort();                                                     \
		} else if (brAssertAction_ == ::Berta::AssertAction::Break) {           \
			BT_DEBUG_BREAK;                                                     \
		}                                                                       \
	} while (false)

#if BT_DEBUG
	#define BT_ASSERT(expression, ...)                                          \
		do {                                                                    \
			if (!(expression)) [[unlikely]] {                                   \
				BT_ASSERT_DISPATCH(#expression __VA_OPT__(,) __VA_ARGS__);      \
			}                                                                   \
		} while (false)

	#define BT_ASSERT_ERROR(...)                                                \
		do {                                                                    \
			BT_ASSERT_DISPATCH("" __VA_OPT__(,) __VA_ARGS__);                   \
		} while (false)

	#define BT_VERIFY(expression, ...)                                          \
		BT_ASSERT(expression __VA_OPT__(,) __VA_ARGS__)
#else
	#define BT_ASSERT(expression, ...) ((void)0)
	#define BT_ASSERT_ERROR(...)       ((void)0)
	#define BT_VERIFY(expression, ...)                                          \
		do {                                                                    \
			if (!(expression)) [[unlikely]] {                                   \
				if (::Berta::Assert::ReportFailure(                             \
						::std::source_location::current(),                      \
						#expression __VA_OPT__(,) __VA_ARGS__)                  \
					== ::Berta::AssertAction::Abort) {                          \
					::std::abort();                                             \
				}                                                               \
			}                                                                   \
		} while (false)
#endif

#endif
