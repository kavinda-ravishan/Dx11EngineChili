#pragma once
#include <DX3D/Graphics/Bindable/Bindable.hpp>

namespace dx3d {
	class BSampler final : public Bindable {
	public:
		BSampler(const BindableDesc& desc, Graphics& graphics, const bool aniso_enable, const bool reflect);
		void Bind(Graphics& graphics) noexcept override;

		static std::shared_ptr<BSampler> Resolve(const BindableDesc& desc, Graphics& graphics, const bool aniso_enable = true, const bool reflect = false);
		static std::string GenerateUID(const bool aniso_enable, const bool reflect);
		std::string GetUID() const noexcept override;

	protected:
		Microsoft::WRL::ComPtr<ID3D11SamplerState> _sampler{};
		const bool _aniso_enable{true};
		const bool _reflect{false};
	};
} // namespace dx3d
