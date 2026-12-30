/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_LOG_HEADER
#define BT_LOG_HEADER

#include "Berta/Core/Logger.h"

namespace Berta
{
	class Log
	{
	public:
		static void Initialize();
		static void Shutdown();
		static void Flush();

		[[nodiscard]] static Logger* GetCoreLogger() noexcept { return s_coreLogger.get(); }

		[[nodiscard]] static bool ShouldLogCore(LogLevel level) noexcept
		{
			return s_coreLogger && s_coreLogger->ShouldLog(level);
		}

		template<typename... Args>
		static void WriteCore(
			LogLevel level,
			std::source_location loc,
			std::format_string<Args...> fmt,
			Args&&... args)
		{
			if (s_coreLogger)
			{
				// args... son lvalues aquí: requerido por std::make_format_args en C++20
				s_coreLogger->WriteFormatted(
					level, loc, fmt.get(), std::make_format_args(args...));
			}
		}
		
		// Nueva sobrecarga para strings dinámicos (std::string, std::string_view, const char*)
		static void WriteCore(
			LogLevel level,
			std::source_location loc,
			std::string_view message)
		{
			if (s_coreLogger)
			{
				s_coreLogger->WriteFormatted(
					level, loc, "{}", std::make_format_args(message));
			}
		}
		
		template<typename... Args>
		static void PrintAssertMessage(
			std::source_location loc,
			std::format_string<Args...> fmt,
			Args&&... args)
		{
			if (s_coreLogger)
			{
				// WriteFormatted hace Flush() automático al ser LogLevel::Fatal
				s_coreLogger->WriteFormatted(
					LogLevel::Fatal, loc, fmt.get(), std::make_format_args(args...));
			}
		}

		static void PrintAssertMessage(std::source_location loc)
		{
			if (s_coreLogger)
			{
				s_coreLogger->WriteFormatted(
					LogLevel::Fatal, loc, "Assertion failed.", std::make_format_args());
			}
		}
		
		static void WriteAssertMessage(
			const std::source_location& loc,
			std::string_view message) noexcept;
	private:
		static std::unique_ptr<Logger> s_coreLogger;
	};
}

#ifndef BT_COMPILE_LOG_LEVEL
	#ifdef BT_DEBUG
		#define BT_COMPILE_LOG_LEVEL 0 // Trace en Debug
	#else
		#define BT_COMPILE_LOG_LEVEL 2 // Info en Release/Dist
	#endif
#endif

#define BT_CORE_LOG(level, ...)                                                \
	do {                                                                       \
		const ::Berta::LogLevel brLogLevel_ = (level);                         \
		if (::Berta::Log::ShouldLogCore(brLogLevel_)) {                        \
			::Berta::Log::WriteCore(                                           \
				brLogLevel_, std::source_location::current(), __VA_ARGS__);    \
		}                                                                      \
	} while (false)

#if BT_COMPILE_LOG_LEVEL <= 0
	#define BT_CORE_TRACE(...) BT_CORE_LOG(::Berta::LogLevel::Trace, __VA_ARGS__)
#else
	#define BT_CORE_TRACE(...) ((void)0)
#endif

#if BT_COMPILE_LOG_LEVEL <= 1
	#define BT_CORE_DEBUG(...) BT_CORE_LOG(::Berta::LogLevel::Debug, __VA_ARGS__)
#else
	#define BT_CORE_DEBUG(...) ((void)0)
#endif

#if BT_COMPILE_LOG_LEVEL <= 2
	#define BT_CORE_INFO(...)  BT_CORE_LOG(::Berta::LogLevel::Info, __VA_ARGS__)
#else
	#define BT_CORE_INFO(...)  ((void)0)
#endif

#if BT_COMPILE_LOG_LEVEL <= 3
	#define BT_CORE_WARN(...)  BT_CORE_LOG(::Berta::LogLevel::Warn, __VA_ARGS__)
#else
	#define BT_CORE_WARN(...)  ((void)0)
#endif

#if BT_COMPILE_LOG_LEVEL <= 4
	#define BT_CORE_ERROR(...) BT_CORE_LOG(::Berta::LogLevel::Error, __VA_ARGS__)
#else
	#define BT_CORE_ERROR(...) ((void)0)
#endif

#define BT_CORE_FATAL(...) BT_CORE_LOG(::Berta::LogLevel::Fatal, __VA_ARGS__)

// Ejemplo de asserts modernos compatibles con el preprocesador estándar de MSVC
#if defined(BT_DEBUG)
	#define BT_ASSERT_MSG(expr, ...)                                           \
		do {                                                                   \
			if (!(expr)) {                                                     \
				::Berta::Log::PrintAssertMessage(                              \
					std::source_location::current(), __VA_ARGS__);             \
				__debugbreak();                                                \
			}                                                                  \
		} while (false)
#else
	#define BT_ASSERT_MSG(expr, ...) ((void)0)
#endif

#endif