#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>

// 頂点シェーダーのCSOファイルからの読み込み
HRESULT create_vs_from_cso(ID3D11Device* device,
    const char* cso_name,
    ID3D11VertexShader** vertex_shader,
    ID3D11InputLayout** input_layout,
    D3D11_INPUT_ELEMENT_DESC* input_element_desc,
    UINT num_elements);

// ピクセルシェーダーのCSOファイルからの読み込み
HRESULT create_ps_from_cso(ID3D11Device* device,
    const char* cso_name,
    ID3D11PixelShader** pixel_shader);
