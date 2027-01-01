/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#include "btpch.h"
#include "PlatformAPI.h"
#include <cwchar>

namespace Berta
{
	namespace
	{
		class ScopedClipboard
		{
		public:
			explicit ScopedClipboard(HWND owner = nullptr) noexcept
				: m_isOpen(::OpenClipboard(owner) != FALSE)
			{
			}

			~ScopedClipboard() noexcept
			{
				if (m_isOpen)
				{
					::CloseClipboard();
				}
			}

			ScopedClipboard(const ScopedClipboard&) = delete;
			ScopedClipboard& operator=(const ScopedClipboard&) = delete;
			ScopedClipboard(ScopedClipboard&&) = delete;
			ScopedClipboard& operator=(ScopedClipboard&&) = delete;

			explicit operator bool() const noexcept { return m_isOpen; }

		private:
			bool m_isOpen{ false };
		};

		class ScopedGlobalAlloc
		{
		public:
			explicit ScopedGlobalAlloc(SIZE_T sizeBytes, UINT flags = GMEM_MOVEABLE) noexcept
				: m_handle(::GlobalAlloc(flags, sizeBytes))
			{
			}

			~ScopedGlobalAlloc() noexcept
			{
				if (m_handle)
				{
					::GlobalFree(m_handle);
				}
			}

			ScopedGlobalAlloc(const ScopedGlobalAlloc&) = delete;
			ScopedGlobalAlloc& operator=(const ScopedGlobalAlloc&) = delete;
			ScopedGlobalAlloc(ScopedGlobalAlloc&&) = delete;
			ScopedGlobalAlloc& operator=(ScopedGlobalAlloc&&) = delete;

			HGLOBAL Get() const noexcept { return m_handle; }
			explicit operator bool() const noexcept { return m_handle != nullptr; }

			HGLOBAL Release() noexcept
			{
				return std::exchange(m_handle, nullptr);
			}

		private:
			HGLOBAL m_handle{ nullptr };
		};

		class ScopedGlobalLock
		{
		public:
			explicit ScopedGlobalLock(HGLOBAL handle) noexcept
				: m_handle(handle), m_data(handle ? ::GlobalLock(handle) : nullptr)
			{
			}

			~ScopedGlobalLock() noexcept
			{
				if (m_data)
				{
					::GlobalUnlock(m_handle);
				}
			}

			ScopedGlobalLock(const ScopedGlobalLock&) = delete;
			ScopedGlobalLock& operator=(const ScopedGlobalLock&) = delete;
			ScopedGlobalLock(ScopedGlobalLock&&) = delete;
			ScopedGlobalLock& operator=(ScopedGlobalLock&&) = delete;

			void* Get() const noexcept { return m_data; }

			template <typename T>
			T* As() const noexcept { return static_cast<T*>(m_data); }

			explicit operator bool() const noexcept { return m_data != nullptr; }

		private:
			HGLOBAL m_handle{ nullptr };
			void* m_data{ nullptr };
		};
	}
	
	namespace Platform
	{
		bool GetClipboardText(std::wstring& output)
		{
#ifdef BT_PLATFORM_WINDOWS
			ScopedClipboard clipboard;
			if (!clipboard)
			{
				return false;
			}

			HANDLE hData = ::GetClipboardData(CF_UNICODETEXT);
			if (!hData)
			{
				return false;
			}

			const SIZE_T byteSize = ::GlobalSize(hData);
			if (byteSize < sizeof(wchar_t))
			{
				return false;
			}

			ScopedGlobalLock lock(hData);
			const wchar_t* pszText = lock.As<const wchar_t>();
			if (!pszText)
			{
				return false;
			}

			const std::size_t maxChars = byteSize / sizeof(wchar_t);
			const std::size_t length = ::wcsnlen(pszText, maxChars);
			output.assign(pszText, length);
			return true;
#else
			return false;
#endif
		}

		bool SetClipboardText(const std::wstring& text, API::NativeWindowHandle owner)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (text.size() >= (std::numeric_limits<SIZE_T>::max)() / sizeof(wchar_t))
			{
				return false;
			}

			ScopedClipboard clipboard;
			if (!clipboard || !::EmptyClipboard())
			{
				return false;
			}

			const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
			ScopedGlobalAlloc hMem(bytes);
			if (!hMem)
			{
				return false;
			}

			{
				ScopedGlobalLock lock(hMem.Get());
				if (!lock)
				{
					return false;
				}
				std::memcpy(lock.Get(), text.c_str(), bytes);
			} // Se desbloquea antes de transferir la propiedad a SetClipboardData.

			if (!::SetClipboardData(CF_UNICODETEXT, hMem.Get()))
			{
				return false; // ScopedGlobalAlloc llama a GlobalFree automáticamente.
			}

			(void)hMem.Release(); // Ahora el SO posee el HGLOBAL.
			return true;
#else
			return false;
#endif
		}
	}
}