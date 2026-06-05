#pragma once
#include <d3d11.h>
#include <wrl.h>
#include <cstdint>

class framebuffer
{
public:
    // コンストラクタ：解像度を指定してフレームバッファを作成
    framebuffer(ID3D11Device* device, uint32_t width, uint32_t height);
    virtual ~framebuffer() = default;

    // 描画ターゲットビューと深度ステンシルビュー
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil_view;

    // シェーダーリソースビュー（0: カラーバッファ, 1: 深度バッファ）
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_views[2];

    D3D11_VIEWPORT viewport;

    // バッファのクリア
    void clear(ID3D11DeviceContext* immediate_context,
        float r = 0, float g = 0, float b = 0, float a = 1, float depth = 1);

    // このフレームバッファを描画先として有効化
    void activate(ID3D11DeviceContext* immediate_context);

    // 描画先を元（バックバッファ等）に戻す
    void deactivate(ID3D11DeviceContext* immediate_context);

private:
    // activate前の状態を保存するための変数
    UINT viewport_count{ D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE };
    D3D11_VIEWPORT cached_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> cached_render_target_view;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> cached_depth_stencil_view;
};