#pragma once
#include <array>
#include <optional>
#include <DX3D/Graphics/Bindable/BindableCommon.hpp>
#include <DX3D/Graphics/Graphics.hpp>
#include <DX3D/Graphics/DepthStencil.hpp>
#include <DX3D/Graphics/RenderTarget.hpp>
#include <DX3D/Graphics/RenderJobs/Pass.hpp>
#include <DX3D/Graphics/RenderJobs/Job.hpp>
#include <DX3D/Graphics/BlurPack.hpp>

namespace dx3d {

	class FrameCommander : public Base {
	public:
		FrameCommander(const BaseDesc& desc, Graphics& graphics)
			:
			Base(desc),
			_ds(desc, graphics, graphics.GetWidth(), graphics.GetHeight()),
			_rt1(std::in_place, desc, graphics, graphics.GetWidth() / _down_factor, graphics.GetHeight() / _down_factor),
			_rt2(std::in_place, desc, graphics, graphics.GetWidth() / _down_factor, graphics.GetHeight() / _down_factor),
			_blur(desc, graphics, 7, 2.6f, "BlurOutline_PS.cso")
		{
			// setup fullscreen geometry
			dx3d_dvtx::VertexLayout lay;
			lay.Append(dx3d_dvtx::VertexLayout::Position2D);
			dx3d_dvtx::VertexBuffer buf_full{ lay };
			buf_full.EmplaceBack(DirectX::XMFLOAT2{ -1,1 });
			buf_full.EmplaceBack(DirectX::XMFLOAT2{ 1,1 });
			buf_full.EmplaceBack(DirectX::XMFLOAT2{ -1,-1 });
			buf_full.EmplaceBack(DirectX::XMFLOAT2{ 1,-1 });
			_vb_full_ptr = BVertexBuffer::Resolve(BINDABLE_DESC, graphics, "$Full", std::move(buf_full));
			std::vector<unsigned short> indices{ 0,1,2,1,3,2 };
			_ib_full_ptr = BIndexBuffer::Resolve(BINDABLE_DESC, graphics, "$Full", std::move(indices));

			// setup fullscreen shaders
			_vs_full_ptr = BVertexShader::Resolve(BINDABLE_DESC, graphics, "FullScreen_VS.cso");
			_layout_full_ptr = BInputLayout::Resolve(BINDABLE_DESC, graphics, lay, _vs_full_ptr->GetBytecode());
			_sampler_full_point = BSampler::Resolve(BINDABLE_DESC, graphics, false, true);
			_sampler_full_bilin = BSampler::Resolve(BINDABLE_DESC, graphics, true, true);
			_blender_merge_pre = BBlender::Resolve(BINDABLE_DESC, graphics, true);
		}

		void Accept(Job job, size_t target) noexcept {
			_passes[target].Accept(job);
		}

		void Execute(Graphics& graphics) noxnd {
			// normally this would be a loop with each pass defining its setup / etc.
			// and later on it would be a complex graph with parallel execution contingent
			// on input / output requirements

			// setup render target used for normal passes
			_ds.Clear(graphics);
			_rt1->Clear(graphics);
			graphics.BindSwapBuffer(_ds);

			// main phong lighting pass
			BBlender::Resolve(BINDABLE_DESC, graphics, false)->Bind(graphics);
			BStencil::Resolve(BINDABLE_DESC, graphics, BStencil::Mode::Off)->Bind(graphics);
			_passes[0].Execute(graphics);
			// outline masking pass
			BStencil::Resolve(BINDABLE_DESC, graphics, BStencil::Mode::Write)->Bind(graphics);
			BNullPixelShader::Resolve(BINDABLE_DESC, graphics)->Bind(graphics);
			_passes[1].Execute(graphics);
			// outline drawing pass
			_rt1->BindAsTarget(graphics);
			BStencil::Resolve(BINDABLE_DESC, graphics, BStencil::Mode::Off)->Bind(graphics);
			_passes[2].Execute(graphics);

			// fullscreen blur h-pass
			_rt2->BindAsTarget(graphics);
			_rt1->BindAsTexture(graphics, 0);
			_vb_full_ptr->Bind(graphics);
			_ib_full_ptr->Bind(graphics);
			_vs_full_ptr->Bind(graphics);
			_layout_full_ptr->Bind(graphics);
			_sampler_full_point->Bind(graphics);
			_blur.Bind(graphics);
			_blur.SetHorizontal(graphics);
			graphics.DrawIndexed(_ib_full_ptr->GetCount());

			// fullscreen blur v-pass + combine
			graphics.BindSwapBuffer(_ds);
			_rt2->BindAsTexture(graphics, 0u);
			_blender_merge_pre->Bind(graphics);
			_sampler_full_bilin->Bind(graphics);
			BStencil::Resolve(BINDABLE_DESC, graphics, BStencil::Mode::Mask)->Bind(graphics);
			_blur.SetVertical(graphics);
			graphics.DrawIndexed(_ib_full_ptr->GetCount());
		}

		void Reset() noexcept {
			for (auto& p : _passes) {
				p.Reset();
			}
		}

		void ShowWindows(Graphics& graphics) {
			if (ImGui::Begin("Blur"))
			{
				if (ImGui::SliderInt("Down Factor", &_down_factor, 1, 16))
				{
					_rt1.emplace(BaseDesc{ GetLogger() }, graphics, graphics.GetWidth() / _down_factor, graphics.GetHeight() / _down_factor);
					_rt2.emplace(BaseDesc{ GetLogger() }, graphics, graphics.GetWidth() / _down_factor, graphics.GetHeight() / _down_factor);
				}
				_blur.RenderWidgets(graphics);
			}
			ImGui::End();
		}

	private:
		std::array<Pass, 3> _passes{};
		int _down_factor{ 1 };
		DepthStencil _ds;
		std::optional<RenderTarget> _rt1;
		std::optional<RenderTarget> _rt2;
		BlurPack _blur;
		std::shared_ptr<BVertexBuffer> _vb_full_ptr{};
		std::shared_ptr<BIndexBuffer> _ib_full_ptr{};
		std::shared_ptr<BVertexShader> _vs_full_ptr{};
		std::shared_ptr<BInputLayout> _layout_full_ptr{};
		std::shared_ptr<BSampler> _sampler_full_ptr{};
		std::shared_ptr<BSampler> _sampler_full_point{};
		std::shared_ptr<BSampler> _sampler_full_bilin{};
		std::shared_ptr<BBlender> _blender_merge_pre{};
	};
} // namespace dx3d
