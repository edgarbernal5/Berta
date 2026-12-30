/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#include "btpch.h"
#include "Log.h"

#include "Berta/Core/Logging/LogSinks.h"

namespace Berta
{
	void Log::WriteAssertMessage(const std::source_location& loc, std::string_view message) noexcept
	{
		try
		{
			if (s_coreLogger)
			{
				s_coreLogger->WriteFormatted(
					LogLevel::Fatal,
					loc,
					"{}",
					std::make_format_args(message),
					/*bypassFilter=*/true);
				return;
			}

			// Fallback antes de Log::Initialize() o tras Log::Shutdown()
			LogRecord fallback;
			fallback.Level = LogLevel::Fatal;
			fallback.Timestamp = std::chrono::system_clock::now();
			fallback.ThreadId = GetCurrentOSThreadId();
			fallback.Location = loc;
			fallback.Category = "Core";
			fallback.Message.assign(message);
			WriteEmergencyRecord(fallback);
		}
		catch (...)
		{
		}
	}

	std::unique_ptr<Logger> Log::s_coreLogger;

	void Log::Initialize()
	{
		if (s_coreLogger)
		{
			return;
		}

		auto core = std::make_unique<Logger>("Core", /*async=*/true);

#if defined(BT_DEBUG)
		core->SetMinLevel(LogLevel::Trace);
#else
		core->SetMinLevel(LogLevel::Info);
#endif

		core->AddSink(std::make_unique<ConsoleSink>(/*enableColors=*/true));
		core->AddSink(std::make_unique<FileSink>("Logs/Berta.log", /*append=*/false));
#if defined(BT_PLATFORM_WINDOWS)
		core->AddSink(std::make_unique<DebugOutputSink>(/*onlyWhenDebuggerAttached=*/false));
#endif

		s_coreLogger = std::move(core);
	}

	void Log::Shutdown()
	{
		// Destruye Logger -> Impl::Stop(): drena cola, hace Flush() y join() de std::jthread
		s_coreLogger.reset();
	}

	void Log::Flush()
	{
		if (s_coreLogger)
		{
			s_coreLogger->Flush();
		}
	}
}