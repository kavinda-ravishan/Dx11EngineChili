#pragma once
#include <bitset>
#include <DX3D/Core/Base.hpp>

namespace dx3d {
	class Keyboard final : public Base {
		friend class Window;

	public:
		explicit Keyboard(const KeyboardDesc& desc);
		~Keyboard();

		void Clear() noexcept;

		char GetCharKey() const noexcept;
		bool KeyIsPressed(unsigned char keycode) const noexcept;
	
	private:
		static constexpr unsigned int _s_n_keys{ 256u };
		
		char _key{'\0'};
		std::bitset<_s_n_keys> _keystates{};

	private:
		void OnKeyReleased(unsigned char keycode) noexcept;
		void OnKeyPressed(unsigned char keycode) noexcept;
		void OnChar(char character) noexcept;

		void ClearState() noexcept;

		bool AutoRepeatIsEnabled();
	};
} // namespace dx3d
