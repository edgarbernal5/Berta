/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_LOGGER_HEADER
#define BT_LOGGER_HEADER

#include "Berta/Core/Logging/LogTypes.h"
#include <format>
#include <memory>

namespace Berta
{
	class Logger
	{
	public:
		explicit Logger(std::string_view category, bool async = true);
		~Logger();

		Logger(const Logger&) = delete;
		Logger& operator=(const Logger&) = delete;
		Logger(Logger&&) = delete;
		Logger& operator=(Logger&&) = delete;

		void AddSink(std::unique_ptr<ISink> sink);
		void SetMinLevel(LogLevel level) noexcept;
		[[nodiscard]] LogLevel GetMinLevel() const noexcept;
		[[nodiscard]] bool ShouldLog(LogLevel level) const noexcept;

		void WriteFormatted(
			LogLevel level,
			const std::source_location& loc,
			std::string_view fmt,
			std::format_args args,
			bool bypassFilter = false);

		void Flush();

	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;
	};
}

#endif