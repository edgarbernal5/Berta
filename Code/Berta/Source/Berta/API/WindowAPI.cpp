/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#include "btpch.h"
#include "WindowAPI.h"

namespace Berta
{
#ifdef BT_PLATFORM_WINDOWS
	HINSTANCE GetModuleInstance();
#endif

	namespace API
	{
		namespace
		{
#ifdef BT_PLATFORM_WINDOWS
			constexpr std::wstring_view DEFAULT_WINDOW_TITLE = L"Berta Window";

			constexpr RECT CreateScaledRect(const Rectangle& rectangle, float scalingFactor)
			{
				return RECT{
					static_cast<LONG>(rectangle.X * scalingFactor),
					static_cast<LONG>(rectangle.Y * scalingFactor),
					static_cast<LONG>((rectangle.X + rectangle.Width) * scalingFactor),
					static_cast<LONG>((rectangle.Y + rectangle.Height) * scalingFactor)
				};
			}
			
			struct NonClientBorderSize
		    {
		        int Width{ 0 };
		        int Height{ 0 };
		    };

		    NonClientBorderSize GetNonClientBorderSize(HWND hwnd) noexcept
		    {
		        ::RECT clientRect{};
		        ::RECT windowRect{};
		        if (!::GetClientRect(hwnd, &clientRect) || !::GetWindowRect(hwnd, &windowRect))
		        {
		            return {};
		        }

		        return {
		            static_cast<int>((windowRect.right - windowRect.left) - clientRect.right),
		            static_cast<int>((windowRect.bottom - windowRect.top) - clientRect.bottom)
		        };
		    }

		    Berta::Rectangle GetMonitorWorkAreaFromHandle(HMONITOR hMonitor) noexcept
		    {
		        if (!hMonitor)
		        {
		            return {};
		        }

		        ::MONITORINFO monitorInfo{};
		        monitorInfo.cbSize = sizeof(::MONITORINFO);
		        if (!::GetMonitorInfo(hMonitor, &monitorInfo))
		        {
		            return {};
		        }

		        const auto& rcWork = monitorInfo.rcWork;
		        return Berta::Rectangle{
		            static_cast<int>(rcWork.left),
		            static_cast<int>(rcWork.top),
		            rcWork.right > rcWork.left ? static_cast<uint32_t>(rcWork.right - rcWork.left) : 0u,
		            rcWork.bottom > rcWork.top ? static_cast<uint32_t>(rcWork.bottom - rcWork.top) : 0u
		        };
		    }
		}
#endif

		NativeWindowResult CreateNativeWindow(NativeWindowHandle parentHandle, const Rectangle& rectangle, const FormStyle& formStyle, bool isNested)
		{
#ifdef BT_PLATFORM_WINDOWS
			DWORD style = WS_SYSMENU | WS_CLIPCHILDREN;
			DWORD styleEx = WS_EX_NOPARENTNOTIFY;

			if (formStyle.Minimize)
			{
				style |= WS_MINIMIZEBOX;
			}
			if (formStyle.Maximize)
			{
				style |= WS_MAXIMIZEBOX;
			}
			if (formStyle.Sizable)
			{
				style |= WS_THICKFRAME;
			}
			if (formStyle.TitleBarAndCaption)
			{
				style |= WS_OVERLAPPED | WS_CAPTION;
			}
			style |= (isNested ? WS_CHILD : WS_POPUP);

			if (formStyle.AppWindow)
			{
				styleEx |= WS_EX_APPWINDOW;
			}
			else
			{
				styleEx |= WS_EX_TOOLWINDOW;
			}

			if (formStyle.Floating)
			{
				styleEx |= WS_EX_TOPMOST;
			}

			if (isNested)
			{
				style |= WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
			}

			::POINT windowPosition = { rectangle.X, rectangle.Y };
			if (parentHandle && !isNested)
			{
				::ClientToScreen(parentHandle.Handle, &windowPosition);
			}

			HINSTANCE hInstance = GetModuleInstance();
			
			::RECT windowRect = { 
				windowPosition.x, 
				windowPosition.y, 
				windowPosition.x + static_cast<int>(rectangle.Width), 
				windowPosition.y + static_cast<int>(rectangle.Height) 
			};
			
			UINT dpi = GetNativeWindowDPI(parentHandle);
			::AdjustWindowRectExForDpi(&windowRect, style, FALSE, styleEx, dpi);

			int finalWidth = windowRect.right - windowRect.left;
			int finalHeight = windowRect.bottom - windowRect.top;
			
			HWND hwnd = ::CreateWindowEx(
				styleEx,
				isNested ? L"BertaNestedInternalClass" : L"BertaInternalClass",
				DEFAULT_WINDOW_TITLE.data(),
				style,
				windowPosition.x,
				windowPosition.y,
				finalWidth,
				finalHeight,
				parentHandle.Handle,
				nullptr,
				hInstance,
				nullptr
			);
			
			if (!hwnd)
			{
				BT_CORE_ERROR("CreateWindow Failed.");

				return {};
			}
			
			auto borderWidth = finalWidth - rectangle.Width;
			auto borderHeight = finalHeight - rectangle.Height;
			
			return NativeWindowResult
			{
				{ hwnd },
				{ rectangle.Width, rectangle.Height },
				{ borderWidth, borderHeight},
				dpi
			};
#else
			return {};
#endif
		}

		void CaptionNativeWindow(NativeWindowHandle nativeHandle, const std::wstring& caption)
		{
#ifdef BT_PLATFORM_WINDOWS
			::SetWindowText(nativeHandle.Handle, caption.c_str());
#else
#endif
		}

		std::wstring GetCaptionNativeWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			int length = ::GetWindowTextLength(nativeHandle.Handle);
			if (length > 0)
			{
				std::wstring result(length + 1, L'\0');
				::GetWindowText(nativeHandle.Handle, result.data(), length + 1);
				result.resize(length);
				
				return result;
			}
#else
#endif
			return {};
		}

		void DestroyNativeWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (!::DestroyWindow(nativeHandle.Handle))
			{
				BT_CORE_ERROR("DestroyWindow Failed. GetLastError() = {}", ::GetLastError());
			}
#else
#endif
		}

		void ShowNativeWindow(NativeWindowHandle nativeHandle, bool visible, bool active)
		{
#ifdef BT_PLATFORM_WINDOWS
			::ShowWindow(nativeHandle.Handle, visible ? (active ? SW_SHOW : SW_SHOWNA) : SW_HIDE);
			if (visible)
			{
				::UpdateWindow(nativeHandle.Handle);
			}
#endif
		}

		void UpdateWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			// Fuerza un WM_PAINT inmediato si hay regiones invalidadas por RefreshWindow
			::UpdateWindow(nativeHandle.Handle);
#endif
		}

		void RefreshWindow(NativeWindowHandle nativeHandle, bool forceEraseBackground)
		{
#ifdef BT_PLATFORM_WINDOWS
			::InvalidateRect(nativeHandle.Handle, nullptr, forceEraseBackground ? TRUE : FALSE);
#endif
		}

		void RefreshWindow(NativeWindowHandle nativeHandle, const Rectangle* area, bool forceEraseBackground)
		{
#ifdef BT_PLATFORM_WINDOWS
			// REGLA DE ORO WIN32: forceEraseBackground casi siempre debe ser FALSE
			// si usas Direct2D o Double Buffering, para evitar parpadeos blancos.
			if (area)
			{
				RECT rect = area->ToRECT();
				::InvalidateRect(nativeHandle.Handle, &rect, forceEraseBackground ? TRUE : FALSE);
				return;
			}
			
			::InvalidateRect(nativeHandle.Handle, nullptr, forceEraseBackground ? TRUE : FALSE);
#endif
		}

		void ValidateWindow(NativeWindowHandle nativeHandle, const Rectangle* area)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (area)
			{
				RECT rect = area->ToRECT();
				::ValidateRect(nativeHandle.Handle, &rect);
				return;
			}
			
			::ValidateRect(nativeHandle.Handle, nullptr);
#endif
		}

		void ActivateWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			auto& hWnd = nativeHandle.Handle;
			if (!::IsWindow(hWnd))
			{
				return;
			}
			::EnableWindow(hWnd, true);
			::SetActiveWindow(hWnd);
			::SetForegroundWindow(hWnd);
#endif
		}
		
		void ActivateOwnerWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			auto ownerhWnd = ::GetWindow(nativeHandle.Handle, GW_OWNER);
			ActivateWindow({ownerhWnd});
#endif
		}

		void EnableWindow(NativeWindowHandle nativeHandle, bool isEnabled)
		{
#ifdef BT_PLATFORM_WINDOWS
			::EnableWindow(nativeHandle.Handle, isEnabled);
#else
#endif
		}

		NativeWindowHandle GetParentWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			return { ::GetAncestor(nativeHandle.Handle, GA_PARENT) };
#else
			return {};
#endif
		}

		NativeWindowHandle GetOwnerWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			return { ::GetWindow(nativeHandle.Handle, GW_OWNER) };
#else
			return {};
#endif
		}

		void SetParentWindow(NativeWindowHandle nativeHandle, NativeWindowHandle newParentHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			auto previous = ::SetParent(nativeHandle.Handle, newParentHandle.Handle);
			if (previous)
			{
				::PostMessage(previous, WM_CHANGEUISTATE, UIS_INITIALIZE, (LPARAM)0);
			}
			/*LRESULT lresultChild = ::SendMessage(nativeHandle.Handle, WM_CHANGEUISTATE, uistateChild, (LPARAM)0);
			if (lresultChild != 0) {
				printf("\n\n Child -> Change UI State Error %i", GetLastError()); 
			}

			LRESULT lresultParent = ::SendMessage(newParentHandle.Handle, WM_CHANGEUISTATE, uistateParent, (LPARAM)0);*/

			::SetWindowPos(nativeHandle.Handle, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
#endif
		}

		void MoveWindow(NativeWindowHandle nativeHandle, const Rectangle& newArea, bool forceRepaint)
		{
#ifdef BT_PLATFORM_WINDOWS
			int x = newArea.X;
			int y = newArea.Y;
			HWND owner = ::GetWindow(nativeHandle.Handle, GW_OWNER);
			if (owner)
			{
				::RECT ownerRECT;
				::GetWindowRect(owner, &ownerRECT);
				::POINT positionRECT = { ownerRECT.left, ownerRECT.top };
				::ScreenToClient(owner, &positionRECT);
				x += (ownerRECT.left - positionRECT.x);
				y += (ownerRECT.top - positionRECT.y);
			}

			RECT clientRECT, windowAreaRECT;
			::GetClientRect(nativeHandle.Handle, &clientRECT);
			::GetWindowRect(nativeHandle.Handle, &windowAreaRECT);
			auto borderWidth = (windowAreaRECT.right - windowAreaRECT.left) - clientRECT.right;
			auto borderHeight = (windowAreaRECT.bottom - windowAreaRECT.top) - clientRECT.bottom;

			::MoveWindow(nativeHandle.Handle, x, y, newArea.Width + borderWidth, newArea.Height + borderHeight, forceRepaint ? TRUE : FALSE);
#endif
		}

		void MoveWindow(NativeWindowHandle nativeHandle, const Point& newPosition, bool forceRepaint)
		{
#ifdef BT_PLATFORM_WINDOWS
			::RECT nativeRECT;
			::GetWindowRect(nativeHandle.Handle, &nativeRECT);
			HWND owner = ::GetWindow(nativeHandle.Handle, GW_OWNER);

			auto adjustedPosition = newPosition;
			if (owner)
			{
				::RECT ownerRECT;
				::GetWindowRect(owner, &ownerRECT);
				::POINT ownerPosition = { ownerRECT.left, ownerRECT.top };
				::ScreenToClient(owner, &ownerPosition);
				adjustedPosition.X += (ownerRECT.left - ownerPosition.x);
				adjustedPosition.Y += (ownerRECT.top - ownerPosition.y);
			}

			::MoveWindow(nativeHandle.Handle, adjustedPosition.X, adjustedPosition.Y, nativeRECT.right - nativeRECT.left, nativeRECT.bottom - nativeRECT.top, forceRepaint ? TRUE : FALSE);
#endif
		}

		void ResizeWindow(NativeWindowHandle nativeHandle, const Size& newSize)
		{
#ifdef BT_PLATFORM_WINDOWS
			::RECT nativeRECT;
			::GetWindowRect(nativeHandle.Handle, &nativeRECT);
			HWND owner = ::GetWindow(nativeHandle.Handle, GW_OWNER);
			HWND parent = ::GetParent(nativeHandle.Handle);

			if (parent && (parent != owner))
			{
				::POINT pos = { nativeRECT.left, nativeRECT.top };
				::ScreenToClient(parent, &pos);
				nativeRECT.left = pos.x;
				nativeRECT.top = pos.y;
			}

			::MoveWindow(nativeHandle.Handle, nativeRECT.left, nativeRECT.top, static_cast<int>(newSize.Width), static_cast<int>(newSize.Height), true);
#else

#endif
		}

		Point GetWindowPosition(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			::RECT nativeRECT;
			::GetWindowRect(nativeHandle.Handle, &nativeRECT);
			HWND ownerOrParentHwnd = ::GetWindow(nativeHandle.Handle, GW_OWNER);

			if (!ownerOrParentHwnd)
			{
				ownerOrParentHwnd = ::GetParent(nativeHandle.Handle);
			}

			if (ownerOrParentHwnd)
			{
				::POINT position = { nativeRECT.left, nativeRECT.top };
				::ScreenToClient(ownerOrParentHwnd, &position);
				return { position.x, position.y };
			}
			return { nativeRECT.left, nativeRECT.top };
#else
			return {};
#endif
		}

		void CaptureWindow(NativeWindowHandle nativeHandle, bool capture)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (capture)
			{
				::SetCapture(nativeHandle.Handle);
			}
			else if (!::ReleaseCapture())
			{
				BT_CORE_ERROR("ReleaseCapture ::GetLastError() = {}", ::GetLastError());
			}
#endif
		}

		uint32_t GetNativeWindowDPI(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (nativeHandle.Handle == nullptr)
			{
				return ::GetDpiForSystem();
			}
			return ::GetDpiForWindow(nativeHandle.Handle);
#else
			return 96u;
#endif
		}

		bool ChangeCursor(NativeWindowHandle nativeHandle, Cursor newCursor, NativeCursor& nativeCursor)
		{
#ifdef BT_PLATFORM_WINDOWS
			const wchar_t* cursorName = IDC_ARROW;

			switch (newCursor)
			{
			case Cursor::Default:
				cursorName = IDC_ARROW;
				break;

			case Cursor::Wait:
				cursorName = IDC_WAIT;
				break;

			case Cursor::IBeam:
				cursorName = IDC_IBEAM;
				break;

			case Cursor::SizeWE:
				cursorName = IDC_SIZEWE;
				break;

			case Cursor::SizeNS:
				cursorName = IDC_SIZENS;
				break;
			}

			nativeCursor.Handle = ::LoadCursor(nullptr, cursorName);
			auto thisCursor = reinterpret_cast<HCURSOR>(::GetClassLongPtr(nativeHandle.Handle, GCLP_HCURSOR));
			if (thisCursor != nativeCursor.Handle)
			{
				::SetClassLongPtr(nativeHandle.Handle, GCLP_HCURSOR, reinterpret_cast<LONG_PTR>(nativeCursor.Handle));
			}
#endif
			return true;
		}

		Size GetPrimaryMonitorSize()
		{
#ifdef BT_PLATFORM_WINDOWS
			return {
				static_cast<uint32_t>(::GetSystemMetrics(SM_CXSCREEN)), 
				static_cast<uint32_t>(::GetSystemMetrics(SM_CYSCREEN))
			};
#else
			return {};
#endif
		}

		Rectangle GetMonitorWorkArea(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (!nativeHandle.Handle)
			{
				return {};
			}

			return GetMonitorWorkAreaFromHandle(::MonitorFromWindow(nativeHandle.Handle, MONITOR_DEFAULTTONEAREST));
#else
			return {};
#endif
		}

		Rectangle GetMonitorWorkArea(const Point& point)
		{
#ifdef BT_PLATFORM_WINDOWS
			::POINT pt{ point.X, point.Y };
			return GetMonitorWorkAreaFromHandle(::MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST));
#else
			return {};
#endif
		}

		Point GetScreenMousePosition()
		{
#ifdef BT_PLATFORM_WINDOWS
			::POINT nativePoint;
			::GetCursorPos(&nativePoint);

			return Point(nativePoint.x, nativePoint.y);
#else
			return {};
#endif
		}

		Point GetPointClientToScreen(NativeWindowHandle nativeHandle, const Point& point)
		{
#ifdef BT_PLATFORM_WINDOWS
			::POINT pointNative = { point.X, point.Y };
			if (::ClientToScreen(nativeHandle.Handle, &pointNative))
			{
				return { static_cast<int>(pointNative.x), static_cast<int>(pointNative.y) };
			}
			return {};
#else
			return {};
#endif
		}

		Point GetPointScreenToClient(NativeWindowHandle nativeHandle, const Point& point)
		{
#ifdef BT_PLATFORM_WINDOWS
			::POINT pointNative = { point.X, point.Y };
			if (::ScreenToClient(nativeHandle.Handle, &pointNative))
			{
				return { static_cast<int>(pointNative.x), static_cast<int>(pointNative.y) };
			}

			return point;
#else
			return {};
#endif
		}

		void SendCustomMessage(API::NativeWindowHandle nativeHandle, std::function<void()> body)
		{
#ifdef BT_PLATFORM_WINDOWS
			auto param = new CustomCallbackMessage();
			param->Body = body;

			::PostMessage(nativeHandle.Handle, static_cast<UINT>(CustomMessageId::CustomCallback), reinterpret_cast<WPARAM>(param), 0);
#endif
		}

		void SendDpiChanged(NativeWindowHandle nativeHandle, uint32_t oldDpi, uint32_t newDpi, const Rectangle& newArea)
		{
#ifdef BT_PLATFORM_WINDOWS
			::RECT rect{};
			rect.left = newArea.X;
			rect.right = newArea.X + newArea.Width;
			rect.top = newArea.Y;
			rect.bottom = newArea.Y + newArea.Height;

			::SendMessage(nativeHandle.Handle, WM_DPICHANGED, MAKELPARAM(oldDpi, newDpi), reinterpret_cast<LPARAM>(&rect));
#endif
		}

		void EnterSizeMoveWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			::SendMessage(nativeHandle.Handle, WM_ENTERSIZEMOVE, 0, 0);
#endif
		}

		void ExitSizeMoveWindow(NativeWindowHandle nativeHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			::SendMessage(nativeHandle.Handle, WM_EXITSIZEMOVE, 0, 0);
#endif
		}

		NativeWindowHandle GetFocusWindow()
		{
#ifdef BT_PLATFORM_WINDOWS
			return {::GetFocus()};
#else
			return {};
#endif
		}

		void SetFocusWindow(NativeWindowHandle nativeWindowHandle)
		{
#ifdef BT_PLATFORM_WINDOWS
			if (nativeWindowHandle && ::IsWindow(nativeWindowHandle.Handle) && nativeWindowHandle.Handle != ::GetFocus())
			{
				::SetFocus(nativeWindowHandle.Handle);
			}
#endif
		}
	}
}