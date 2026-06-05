#include "fullscreen_quad.hlsli"

#define POINT 0
#define LINEAR 1
#define ANISOTROPIC 2
SamplerState sampler_states[3] : register(s0);
Texture2D texture_maps[4] : register(t0); // 0: 元画像(使わない), 1: 高輝度画像

cbuffer post_effect_constants : register(b2)
{
    float luminance_threshold;
    float gaussian_sigma; // ブラーの強さ
    float bloom_intensity; // ブルーム強度
    float exposure; // 露出
};

float4 main(VS_OUT pin) : SV_TARGET
{
    uint mip_level = 0, width, height, number_of_levels;
    // 高輝度画像(texture_maps[1])のサイズを取得
    texture_maps[1].GetDimensions(mip_level, width, height, number_of_levels);

    float4 color = texture_maps[0].Sample(sampler_states[ANISOTROPIC], pin.texcoord);
    float alpha = color.a;

    float3 blur_color = 0;
    float gaussian_kernel_total = 0;
    
    // カーネルサイズと分散（ぼけ具合）の調整
    const int gaussian_half_kernel_size = 3; // 半径

    [unroll]
    for (int x = -gaussian_half_kernel_size; x <= +gaussian_half_kernel_size; x += 1)
    {
        [unroll]
        for (int y = -gaussian_half_kernel_size; y <= +gaussian_half_kernel_size; y += 1)
        {
            // ガウス関数の計算
            float gaussian_kernel = exp(-(x * x + y * y) / (2.0 * gaussian_sigma * gaussian_sigma)) /
                                    (2 * 3.14159265358979 * gaussian_sigma * gaussian_sigma);
            
            // 周囲のピクセルをサンプリングして加算
            blur_color += texture_maps[1].Sample(sampler_states[LINEAR], pin.texcoord +
                          float2(x * 1.0 / width, y * 1.0 / height)).rgb * gaussian_kernel;
            
            gaussian_kernel_total += gaussian_kernel;
        }
    }
    
    // 重みの合計で割って正規化
    blur_color /= gaussian_kernel_total;

    color.rgb = color.rgb + blur_color * bloom_intensity;
    
#if 1
    
    // Tone mapping : HDR -> SDR
    color.rgb = 1 - exp(-color.rgb * exposure);
    
#endif
    
#if 1
    
    // Gamma process
    const float GAMMA = 2.2;
    color.rgb = pow(color.rgb, 1.0 / GAMMA);
    
#endif

    // 元の色(color.rgb) に ぼかした光(blur_color) を加算合成（ブルーム！）
    return float4(color.rgb, alpha);
}