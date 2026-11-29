#pragma once
#include <DX3D/Math/Math.hpp>
#include <DX3D/Graphics/Bindable/BindableCommon.hpp>

namespace dx3d {

	class BlurPack : public Base {
	public:
		BlurPack(const BaseDesc& desc, Graphics& graphics, int radius = 7, float sigma = 2.6f)
			:
			Base(desc),
			_shader(BINDABLE_DESC, graphics, "Blur_PS.cso"),
			_pcb(BINDABLE_DESC, graphics, 0u),
			_ccb(BINDABLE_DESC, graphics, 1u)
		{
			SetKernel(graphics, radius, sigma);
		}

		void Bind(Graphics& graphics) noexcept {
			_shader.Bind(graphics);
			_pcb.Bind(graphics);
			_ccb.Bind(graphics);
		}

		void SetHorizontal(Graphics& graphics) {
			_ccb.Update(graphics, { TRUE });
		}

		void SetVertical(Graphics& graphics) {
			_ccb.Update(graphics, { FALSE });
		}

		// nTaps should be 6sigma - 1
		// for more accurate coefs, need to integrate, but meh :/
		void SetKernel(Graphics& graphics, int radius, float sigma) noxnd {
			assert(radius <= 7);
			Kernel k;
			k.n_taps = radius * 2 + 1;
			float sum = 0.0f;
			for (int i = 0; i < k.n_taps; i++)
			{
				const auto x = float(i - radius);
				const auto g = Gauss(x, sigma);
				sum += g;
				k.coefficients[i].x = g;
			}
			for (int i = 0; i < k.n_taps; i++)
			{
				k.coefficients[i].x /= sum;
			}
			_pcb.Update(graphics, k);
		}

	private:
		struct Kernel {
			int n_taps{};
			float padding[3];
			DirectX::XMFLOAT4 coefficients[15]{};
		};
		struct Control {
			BOOL horizontal;
			float padding[3];
		};

		BPixelShader _shader;
		BPixelConstantBuffer<Kernel> _pcb;
		BPixelConstantBuffer<Control> _ccb;
	};
} // namespace dx3d
