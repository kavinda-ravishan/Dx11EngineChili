#include <sstream>
#include <DX3D/IO/Keyboard.hpp>

dx3d::Keyboard::Keyboard(const KeyboardDesc& desc)
: Base(desc.base)
{
	DX3DLogInfo("Initializing keyboard");
}

dx3d::Keyboard::~Keyboard() {
	DX3DLogInfo("Destroying keyboard");
}

void dx3d::Keyboard::Clear() noexcept {
	_key = '\0';
}

char dx3d::Keyboard::GetCharKey() const noexcept {
	return _key;
}

bool dx3d::Keyboard::KeyIsPressed(unsigned char keycode) const noexcept {
	return _keystates[keycode];
}

void dx3d::Keyboard::OnKeyReleased(unsigned char keycode) noexcept {
	std::ostringstream oss;
	oss << "[Keyboard] : " << keycode << " released";
	DX3DLogInfo(oss.str().c_str());

	_keystates[keycode] = false;
}

void dx3d::Keyboard::OnKeyPressed(unsigned char keycode) noexcept {
	std::ostringstream oss;
	oss << "[Keyboard] : " << keycode << " pressed";
	DX3DLogInfo(oss.str().c_str());

	_keystates[keycode] = true;
}

void dx3d::Keyboard::OnChar(char character) noexcept {
	_key = character;

	//std::ostringstream oss;
	//oss << "[Keyboard] : " << "Char " << character;
	//DX3DLogInfo(oss.str().c_str());
}

void dx3d::Keyboard::ClearState() noexcept {
	_key = '\0';
	_keystates.reset();
}

bool dx3d::Keyboard::AutoRepeatIsEnabled() {
	return false;
}
