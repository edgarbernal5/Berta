/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#include "btpch.h"
#include "BasicTypes.h"

#include <algorithm>

namespace Berta
{
#define BT_WINDOWS_ABGR(r, g, b, a)	((uint32_t)(a)<<24 | (uint32_t)(b)<<16 | (uint32_t)(g)<<8 | (uint32_t)(r))
#define BT_WINDOWS_BGR(r, g, b)	((uint32_t)(b)<<16 | (uint32_t)(g)<<8 | (uint32_t)(r))

	const Size Size::Zero = { 0,0 };
	const SizeF SizeF::Zero = { 0.0f,0.0f };

	Rectangle::Rectangle(int x, int y, uint32_t width, uint32_t height) :
		X(x),
		Y(y),
		Width(width),
		Height(height)
	{
	}

	Rectangle::Rectangle(const Size& s) :
		Width(s.Width),
		Height(s.Height)
	{
	}

	Rectangle::Rectangle(const Point& p, const Size& s) :
		X(p.X),
		Y(p.Y),
		Width(s.Width),
		Height(s.Height)
	{
	}

	int Rectangle::Bottom() const noexcept
	{
		return Y + static_cast<int>(Height);
	}

	int Rectangle::Right() const noexcept
	{
		return X + static_cast<int>(Width);
	}

	Point Rectangle::Position() const
	{
		return {X, Y};
	}

#ifdef BT_PLATFORM_WINDOWS
	::RECT Rectangle::ToRECT() const
	{
		return RECT{ static_cast<LONG>(X), static_cast<LONG>(Y), static_cast<LONG>(X + Width), static_cast<LONG>(Y + Height) };
	}
#endif

	bool Rectangle::Contains(const Point& point) const
	{
		return (X <= point.X && point.X < X + static_cast<int>(Width) && Y <= point.Y && point.Y < Y + static_cast<int>(Height));
	}

#ifdef BT_PLATFORM_WINDOWS
	bool Rectangle::Contains(const D2D1_POINT_2F& pointF) const
	{
		return (X <= pointF.x && pointF.x < static_cast<float>(X + Width) && Y <= pointF.y && pointF.y < static_cast<float>(Y + Height));
	}
#endif

	bool Rectangle::Intersects(const Rectangle& other) const
	{
		return !(this->X + (int)this->Width <= other.X || other.X + (int)other.Width <= this->X ||
			this->Y + (int)this->Height <= other.Y || other.Y + (int)other.Height <= this->Y);
	}

	bool Rectangle::Contains(const Rectangle& other) const
	{
		return other.X >= this->X && other.X + (int)other.Width <= (int)this->Width &&
			other.Y >= this->Y && other.Y + (int)other.Height <= (int)this->Height;
	}

	Rectangle::operator Size() const
	{
		return Size{ Width, Height };
	}

	Rectangle::operator Point() const
	{
		return { X, Y };
	}

#ifdef BT_PLATFORM_WINDOWS
	Rectangle::operator D2D1_RECT_F() const
	{
		return { static_cast<FLOAT>(X), static_cast<FLOAT>(Y), static_cast<FLOAT>(X + Width), static_cast<FLOAT>(Y + Height) };
	}
#endif

	Size Size::operator-(const Size& other) const
	{
		return { Width - other.Width, Height - other.Height };
	}

	Size Size::operator*(float scalar) const
	{
		return { static_cast<uint32_t>(Width * scalar), static_cast<uint32_t>(Height * scalar) };
	}

	Size& Size::operator*=(uint32_t scalar) noexcept
	{
		Width *= scalar;
		Height *= scalar;
		return *this;
	}

	Size& Size::operator*=(float scalar) noexcept
	{
		Width *= scalar;
		Height *= scalar;
		return *this;
	}

	Size& Size::operator/=(uint32_t scalar) noexcept
	{
		Width /= scalar;
		Height /= scalar;
		return *this;
	}

	Rectangle Size::ToRectangle() const
	{
		return { 0, 0, Width, Height };
	}

	bool Size::IsInside(const Point& point) const
	{
		return point.X >= 0 && point.X < static_cast<int>(Width) && point.Y >= 0 && point.Y < static_cast<int>(Height);
	}

	Size::operator Point() const
	{
		return { static_cast<int>(Width), static_cast<int>(Height) };
	}

	std::ostream& operator<<(std::ostream& os, const Size& size)
	{
		os << "{ Width=" << size.Width << "; Height=" << size.Height << "}";
		return os;
	}
	
	SizeF SizeF::operator-(const SizeF& other) const
	{
		return { Width - other.Width, Height - other.Height };
	}

	SizeF SizeF::operator*(float scalar) const
	{
		return {scalar * Width, scalar * Height};
	}

	SizeF& SizeF::operator*=(float scalar) noexcept
	{
		Width *= scalar;
		Height *= scalar;
		return *this;
	}

	SizeF& SizeF::operator/=(float scalar) noexcept
	{
		Width /= scalar;
		Height /= scalar;
		return *this;
	}

	Color::Color(uint32_t colorABGR)
	{
		A = (uint8_t)((colorABGR & 0xFF000000) >> 24);
		B = (uint8_t)((colorABGR & 0x00FF0000) >> 16);
		G = (uint8_t)((colorABGR & 0x0000FF00) >> 8);
		R = (uint8_t)((colorABGR & 0x000000FF));
	}

	Color::Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
	{
		R = r;
		G = g;
		B = b;
		A = a;
	}

	uint32_t Color::ToBGR() const
	{
		return BT_WINDOWS_BGR(R, G, B);
	}

	Color::operator uint32_t() const
	{
#if BT_PLATFORM_WINDOWS
		return BT_WINDOWS_ABGR(R, G, B, A);
#endif
		return 0;
	}

	Color::operator D2D1_COLOR_F() const
	{
		D2D1_COLOR_F color;
		color.a = static_cast<float>(A) / 255.0f;
		color.r = static_cast<float>(R) / 255.0f;
		color.g = static_cast<float>(G) / 255.0f;
		color.b = static_cast<float>(B) / 255.0f;
		return color;
	}

	std::wstring Color::ToWString() const
	{
		std::wstringstream wss;
    
		// std::setfill y std::setw garantizan que cada canal ocupe 2 caracteres (ej: '0F' en lugar de 'F')
		wss << L"#"
			<< std::hex << std::setfill(L'0') << std::uppercase
			<< std::setw(2) << static_cast<int>(R)
			<< std::setw(2) << static_cast<int>(G)
			<< std::setw(2) << static_cast<int>(B)
			<< std::setw(2) << static_cast<int>(A);
        
		return wss.str();
	}

	void Color::FromWString(const std::wstring& hexStr)
	{
		std::wstring s = hexStr;
    
		// Removemos el prefijo '#' si está presente
		if (!s.empty() && s[0] == L'#')
		{
			s = s.substr(1);
		}

		// Valores por defecto (Blanco, completamente opaco)
		uint8_t r = 255, g = 255, b = 255, a = 255;

		try
		{
			// Parseamos los canales RGB (los primeros 6 caracteres)
			if (s.length() >= 6)
			{
				r = static_cast<uint8_t>(std::stoi(s.substr(0, 2), nullptr, 16));
				g = static_cast<uint8_t>(std::stoi(s.substr(2, 2), nullptr, 16));
				b = static_cast<uint8_t>(std::stoi(s.substr(4, 2), nullptr, 16));
			}
			// Parseamos el canal Alpha si la cadena tiene 8 caracteres
			if (s.length() >= 8)
			{
				a = static_cast<uint8_t>(std::stoi(s.substr(6, 2), nullptr, 16));
			}
		} 
		catch (const std::exception&)
		{
			// Si hay un error de conversión (ej: caracteres no hexadecimales), 
			// la función atrapa la excepción y retorna el color con los valores leídos 
			// hasta el momento del fallo o los valores por defecto.
		}
		
		R = r;
		G = g;
		B = b;
		A = a;
	}

	Color Color::Lighten(float amount) const
	{
		// Aseguramos que el factor esté entre 0 y 1 para evitar desbordamientos
		amount = std::clamp(amount, 0.0f, 1.0f);
    
		// Interpolamos hacia el blanco (255)
		return Color(
			static_cast<uint8_t>(R + (255 - R) * amount),
			static_cast<uint8_t>(G + (255 - G) * amount),
			static_cast<uint8_t>(B + (255 - B) * amount),
			A // El canal Alpha normalmente se preserva
		);
	}

	Color Color::Darken(float amount) const
	{
		// Aseguramos que el factor esté entre 0 y 1
		amount = std::clamp(amount, 0.0f, 1.0f);
    
		// Interpolamos hacia el negro (0). Es equivalente a multiplicar por (1.0 - amount)
		float multiplier = 1.0f - amount;
		return Color(
			static_cast<uint8_t>(R * multiplier),
			static_cast<uint8_t>(G * multiplier),
			static_cast<uint8_t>(B * multiplier),
			A // El canal Alpha normalmente se preserva
		);
	}

	FormStyle FormStyle::Float(bool sizeable)
	{
		return FormStyle{ false, false, sizeable, false, true, false };
	}

	FormStyle FormStyle::Flat()
	{
		return FormStyle{ false, false, false, false, false, false };
	}
}
