/*
* MIT License
* 
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_LOG_FORMATTER_HEADER
#define BT_LOG_FORMATTER_HEADER

#include <algorithm>
#include <format>
#include <string_view>


namespace Berta::LogDetail
{
	inline std::format_context::iterator WriteText(
		std::format_context& ctx,
		std::string_view text)
	{
		auto out = std::copy(text.begin(), text.end(), ctx.out());
		ctx.advance_to(out);
		return out;
	}

	// Base compartida para evitar duplicación y validar especificadores en compile-time.
	// Sin especificador ({}) usa ".3f" por defecto para mantener logs legibles y alineados.
	struct FloatComponentFormatter
	{
		constexpr auto parse(std::format_parse_context& ctx)
		{
			auto it = ctx.begin();
			const auto end = ctx.end();
			if (it == end || *it == '}')
			{
				m_hasCustomSpec = false;
				return it;
			}

			m_hasCustomSpec = true;
			return m_floatFmt.parse(ctx);
		}

	protected:
		std::format_context::iterator WriteFloat(
			float value,
			std::format_context& ctx) const
		{
			auto out = m_hasCustomSpec
				? m_floatFmt.format(value, ctx)
				: std::format_to(ctx.out(), "{:.3f}", value);
			ctx.advance_to(out);
			return out;
		}

		template<typename... Floats>
		std::format_context::iterator WriteTuple(
			std::format_context& ctx,
			std::string_view prefix,
			std::string_view suffix,
			Floats... values) const
		{
			WriteText(ctx, prefix);
			bool first = true;
			([&](float v)
			{
				if (!first)
					WriteText(ctx, ", ");
				first = false;
				WriteFloat(v, ctx);
			}(values), ...);
			return WriteText(ctx, suffix);
		}

		std::formatter<float> m_floatFmt{};
		bool m_hasCustomSpec = false;
	};
}

#endif
