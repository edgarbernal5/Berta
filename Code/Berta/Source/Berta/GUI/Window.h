/*
* MIT License
*
* Copyright (c) 2024 Edgar Bernal (edgar.bernal@gmail.com)
*/

#ifndef BT_WINDOW_HEADER
#define BT_WINDOW_HEADER

#include <string>
#include <vector>

#include "ShortcutManager.h"
#include "Berta/Core/BasicTypes.h"
#include "Berta/GUI/Renderer.h"
#include "Berta/GUI/ControlWindow.h"
#include "Berta/API/WindowAPI.h"

namespace Berta
{
	class Graphics;
	struct ControlEvents;
	struct ControlAppearance;

	enum class WindowType
	{
		Form = 0,		//Native window.
		Control,
		Panel,			//It has no renderer, empty Graphics. Serves as a logical container of Window.
		RenderForm		//D3D / OpenGL / Vulkan renderer. Don't have graphics.
	};

	enum class DrawWindowStatus
	{
		None,
		NeedUpdate,
		Updated
	};

	struct Window
	{
		using Container = std::vector<Window*>;

		Window() = default;
		Window(WindowType type) : Type(type) {}
		~Window();

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;
		Window(Window&&) = delete;
		Window& operator=(Window&&) = delete;
		
		WindowType Type;
		API::NativeWindowHandle RootHandle{};
		API::RootPaintNativeHandle RootPaintHandle{};

#if BT_DEBUG
		std::string Name;
#endif

		std::wstring Title;
		bool Visible{ false };
		
		Size ClientSize{};
		Point Position{};               // Local position relative to parent.
		Point PositionRoot{};           // Absolute position relative to root window.
		Size BorderSize{};
		Size MinSize{};
		Size MaxSize{};
		uint32_t DPI{ 0 };
		float DPIScaleFactor{ 1.0f };
		Padding ClientPadding;

		Renderer Renderer;
		Graphics* RootGraphics{ nullptr };
		std::shared_ptr<ControlAppearance> Appearance{ nullptr };
		std::shared_ptr<ControlEvents> Events{ nullptr };
		std::unique_ptr<ControlWindowInterface> ControlWindowPtr{ nullptr }; //TODO: a lo mejor debemos usar un puntero a ControlBase y eliminamos esta interfaz

		Window* Parent{ nullptr };		//A parent window is directly above a child window in the window hierarchy.
		Window* Owner{ nullptr };		//An owner window is a window that is responsible for another window but not necessarily in a direct hierarchical manner.
		Container Children;

		Window* RootWindow{ nullptr };

		struct WindowFlags
		{
			bool IsEnabled : 1 { false };
			bool IsDisposed : 1 { false };
			bool MakeActive : 1 { false };
			bool isUpdating : 1 { false };
			bool isQueuingBatch : 1 { false };
			bool IgnoreMouseFocus : 1 { false };
			bool AutoDraw : 1 { false };
			bool Borderless : 1 { false }; // TODO
		} Flags{};

		std::wstring TooltipText;
		int DeferredCounter{ 0 };

		Window* MakeTargetWhenInactive{ nullptr };

		struct RenderFormData
		{
			bool AutoRefresh{ false };

			std::function<void()> CustomPaint;
		};
		RenderFormData RenderForAttributes;
		
		ShortcutManager Shortcuts;
		Window* MenuBar{ nullptr };
		
		bool HasCustomPaint() const;

		void Init(ControlBase* control);

		//TODO: JustCtrl_AlignToDipsReturnPixels

		uint32_t ToScale(uint32_t units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			const long rounded = std::lround(static_cast<double>(units) * scale);
			return rounded > 0 ? static_cast<uint32_t>(rounded) : 0u;
		}

		int ToScale(int units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			return static_cast<int>(std::lround(static_cast<double>(units) * scale));
		}

		float ToScale(float units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			return units * scale;
		}

		int ToDownwardScale(int units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			return static_cast<int>(std::lround(static_cast<double>(units) / scale));
		}

		uint32_t ToDownwardScale(uint32_t units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			const long rounded = std::lround(static_cast<double>(units) / scale);
			return rounded > 0 ? static_cast<uint32_t>(rounded) : 0u;
		}

		Size ToScale(const Berta::Size& units) const
		{
			const float scale = (DPIScaleFactor > 0.0f) ? DPIScaleFactor : 1.0f;
			return units * scale;
		}

		bool IsNative() const
		{
			return (Type == WindowType::Form || Type == WindowType::RenderForm);
		}

		bool IsNested() const
		{
			return IsNative() && !Owner && Parent;
		}

		Window* FindFirstNonPanelAncestor() const;
		Window* FindFirstPanelOrFormAncestor() const;
		bool AreParentsVisible() const;
		bool IsVisible() const;
		bool IsAncestorOf(Window* window) const;

		int GetHierarchyIndex() const;

		void MarkForBatching();

		Rectangle GetViewportRect() const;
	private:
		int GetHierarchyIndexInternal(Window* current, Window* target, bool& found) const;
	};
}

#endif