#include <DX3D/Graphics/GraphicsLogUtils.hpp>
#include <DX3D/Graphics/Bindable/BindableCodex.hpp>
#include <DX3D/Graphics/Bindable/Sampler.hpp>

dx3d::BSampler::BSampler(const BindableDesc& desc, Graphics& graphics, const bool aniso_enable, const bool reflect)
	: Bindable(desc), _aniso_enable(aniso_enable), _reflect(reflect)
{
	D3D11_SAMPLER_DESC sampler_desc{ CD3D11_SAMPLER_DESC{ CD3D11_DEFAULT{} } };
	sampler_desc.Filter = aniso_enable ? D3D11_FILTER_ANISOTROPIC : D3D11_FILTER_MIN_MAG_MIP_POINT;
	sampler_desc.AddressU = reflect ? D3D11_TEXTURE_ADDRESS_MIRROR : D3D11_TEXTURE_ADDRESS_WRAP;;
	sampler_desc.AddressV = reflect ? D3D11_TEXTURE_ADDRESS_MIRROR : D3D11_TEXTURE_ADDRESS_WRAP;;
	sampler_desc.MaxAnisotropy = D3D11_REQ_MAXANISOTROPY;

	sampler_desc.BorderColor[0] = 0.0f;
	sampler_desc.BorderColor[1] = 1.0f;
	sampler_desc.BorderColor[2] = 0.0f;
	sampler_desc.BorderColor[3] = 0.0f;

	DX3DGraphicsLogThrowOnFail(
		GetDevice(graphics)->CreateSamplerState(&sampler_desc, &_sampler), 
		"Failed to create sampler"
	);
}

void dx3d::BSampler::Bind(Graphics& graphics) noexcept {
	GetContext(graphics)->PSSetSamplers(0u, 1u, _sampler.GetAddressOf());
}

std::shared_ptr<dx3d::BSampler> dx3d::BSampler::Resolve(const BindableDesc& desc, Graphics& graphics, const bool aniso_enable, const bool reflect) {
	return Codex::Resolve<BSampler>(desc, graphics, aniso_enable, reflect);
}

std::string dx3d::BSampler::GenerateUID(const bool aniso_enable, const bool reflect) {
	using namespace std::string_literals;
	return typeid(BSampler).name() + "#"s + (aniso_enable ? "A"s : "a"s) + (reflect ? "R"s : "W"s);
}

std::string dx3d::BSampler::GetUID() const noexcept {
	return GenerateUID(_aniso_enable, _reflect);
}
