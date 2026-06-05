#include "fullscreen_quad.hlsli"

#define POINT 0
#define LINEAR 1
#define ANISOTROPIC 2
SamplerState sampler_states[3] : register(s0);
Texture2D texture_maps[4] : register(t0); // 0番を使用

cbuffer post_effect_constants : register(b2)
{
    float luminance_threshold;
    float gaussian_sigma;
    float bloom_intensity;
    float exposure;
};

float4 main(VS_OUT pin) : SV_TARGET
{
    // テクスチャ(FB0)から色をサンプリング
    float4 color = texture_maps[0].Sample(sampler_states[ANISOTROPIC], pin.texcoord);
    float alpha = color.a;

    // 輝度(Y)を計算 (Rec.601)
    // 0.299*R + 0.587*G + 0.114*B
    // 計算結果が 0.8 (閾値) を超えたら1.0、それ以外は0.0になるstep関数を使用
    // つまり、明るさが0.8以上のピクセルだけ色を残し、それ以外は黒(0)にする
    color.rgb = step(luminance_threshold, dot(color.rgb, float3(0.299, 0.587, 0.114))) * color.rgb;
    
    return float4(color.rgb, alpha);
}