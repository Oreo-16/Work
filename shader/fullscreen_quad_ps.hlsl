#include "fullscreen_quad.hlsli"

#define POINT 0
#define LINEAR 1
#define ANISOTROPIC 2

SamplerState sampler_states[3] : register(s0); // framework側で設定されているサンプラー
Texture2D texture_map : register(t0); // オフスクリーンレンダリングされたテクスチャ

float4 main(VS_OUT pin) : SV_TARGET
{
    // リニアサンプラーでテクスチャの色を取得して出力
    return texture_map.Sample(sampler_states[LINEAR], pin.texcoord);
}