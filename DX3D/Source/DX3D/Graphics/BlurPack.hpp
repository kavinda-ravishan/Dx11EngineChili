#pragma once
#include <DX3D/Window/ImGUI/imgui.h>
#include <DX3D/Math/Math.hpp>
#include <DX3D/Graphics/Bindable/BindableCommon.hpp>

namespace dx3d {

	class BlurPack : public Base {
	public:
		BlurPack(const BaseDesc& desc, Graphics& graphics, int radius = 7, float sigma = 2.6f, const char* shader = "Blur_PS.cso")
			:
			Base(desc),
			_radius(radius),
			_sigma(sigma),
			_shader(BINDABLE_DESC, graphics, shader),
			_pcb(BINDABLE_DESC, graphics, 0u),
			_ccb(BINDABLE_DESC, graphics, 1u)
		{
			SetKernelGauss(graphics, radius, sigma);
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

		void ShowWindow(Graphics& graphics) {
			ImGui::Begin("Blur");

			bool filter_changed = false;
			{
				const char* items[] = { "Gauss","Box" };
				static const char* cur_item = items[0];
				if (ImGui::BeginCombo("Filter Type", cur_item)) {

					for (int n = 0; n < std::size(items); n++) {
					
						const bool is_selected = (cur_item == items[n]);
						if (ImGui::Selectable(items[n], is_selected)) {
							filter_changed = true;
							cur_item = items[n];

							if (cur_item == items[0]) {
								_kernel_type = KernelType::Gauss;
							} else if (cur_item == items[1]) {
								_kernel_type = KernelType::Box;
							}
						}
						
						if (is_selected) {
							ImGui::SetItemDefaultFocus();
						}
					}
					ImGui::EndCombo();
				}
			}

			bool rad_change = ImGui::SliderInt("Radius", &_radius, 0, 15);
			bool sig_change = ImGui::SliderFloat("Sigma", &_sigma, 0.1f, ImGuiSliderFlags_Logarithmic);
			
			if (rad_change || sig_change || filter_changed) {
				if (_kernel_type == KernelType::Gauss) {
					SetKernelGauss(graphics, _radius, _sigma);
				} else if (_kernel_type == KernelType::Box) {
					SetKernelBox(graphics, _radius);
				}
			}

			ImGui::End();
		}

		// for more accurate coefs, need to integrate, but meh :/
		void SetKernelGauss(Graphics& graphics, int radius, float sigma) noxnd {
			assert(radius <= 15);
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

		void SetKernelBox(Graphics& gfx, int radius) noxnd {
			assert(radius <= _max_radius);
			
			Kernel k;
			k.n_taps = radius * 2 + 1;
			const float c = 1.0f / k.n_taps;
			for (int i = 0; i < k.n_taps; i++)
			{
				k.coefficients[i].x = c;
			}
			_pcb.Update(gfx, k);
		}

	private:
		enum class KernelType {
			Gauss,
			Box,
		};
		
		static constexpr int _max_radius{ 15 };
		struct Kernel {
			int n_taps{};
			float padding[3];
			DirectX::XMFLOAT4 coefficients[(_max_radius * 2) + 1]{};
		};
		
		struct Control {
			BOOL horizontal;
			float padding[3];
		};

		KernelType _kernel_type{ KernelType::Gauss };
		int _radius{};
		float _sigma{};
		BPixelShader _shader;
		BPixelConstantBuffer<Kernel> _pcb;
		BPixelConstantBuffer<Control> _ccb;
	};
} // namespace dx3d
