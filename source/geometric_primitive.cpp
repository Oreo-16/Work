#include "geometric_primitive.h"
#include <sstream>
#include <vector>
#include "shader.h"
#include "misc.h"

geometric_primitive::geometric_primitive(ID3D11Device* device)
{
	//立方体
	{
		// サイズが1.0の正立方体データを作成する（重心を原点にする）。正立方体のコントロールポイント数は8個、 
		// 1つのコントロールポイントの位置には法線の向きが違う頂点が3個あるので頂点情報の総数は8x3=24個、 
		// 頂点情報配列（vertices）にすべて頂点の位置・法線情報を格納する。 
		vertex vertices[24] =
		{
			// 前面 (+Z)
			{{-0.5f, -0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}},
			{{+0.5f, -0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}},
			{{+0.5f, +0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}},
			{{-0.5f, +0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}},

			// 背面 (-Z)
			{{+0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}},
			{{-0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}},
			{{-0.5f, +0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}},
			{{+0.5f, +0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}},

			// 左面 (-X)
			{{-0.5f, -0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}},
			{{-0.5f, -0.5f, +0.5f}, {-1.0f,  0.0f,  0.0f}},
			{{-0.5f, +0.5f, +0.5f}, {-1.0f,  0.0f,  0.0f}},
			{{-0.5f, +0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}},

			// 右面 (+X)
			{{+0.5f, -0.5f, +0.5f}, {+1.0f,  0.0f,  0.0f}},
			{{+0.5f, -0.5f, -0.5f}, {+1.0f,  0.0f,  0.0f}},
			{{+0.5f, +0.5f, -0.5f}, {+1.0f,  0.0f,  0.0f}},
			{{+0.5f, +0.5f, +0.5f}, {+1.0f,  0.0f,  0.0f}},

			// 上面 (+Y)
			{{-0.5f, +0.5f, +0.5f}, { 0.0f, +1.0f,  0.0f}},
			{{+0.5f, +0.5f, +0.5f}, { 0.0f, +1.0f,  0.0f}},
			{{+0.5f, +0.5f, -0.5f}, { 0.0f, +1.0f,  0.0f}},
			{{-0.5f, +0.5f, -0.5f}, { 0.0f, +1.0f,  0.0f}},

			// 底面 (-Y)
			{{-0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}},
			{{+0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}},
			{{+0.5f, -0.5f, +0.5f}, { 0.0f, -1.0f,  0.0f}},
			{{-0.5f, -0.5f, +0.5f}, { 0.0f, -1.0f,  0.0f}},
		};

		// 正立方体は6面持ち、1つの面は2つの3角形ポリゴンで構成されるので3角形ポリゴンの総数は6x2=12個、 
		// 正立方体を描画するために12回の3角形ポリゴン描画が必要、よって参照される頂点情報は12x3=36回、 
		// 3角形ポリゴンが参照する頂点情報のインデックス（頂点番号）を描画順に配列（indices）に格納する。 
		// 時計回りが表面になるように格納すること。 
		uint32_t indices[36] =
		{
			// 前面
			0, 1, 2,  0, 2, 3,
			// 背面
			4, 5, 6,  4, 6, 7,
			// 左面
			8, 9,10,  8,10,11,
			// 右面
			12,13,14, 12,14,15,
			// 上面
			16,17,18, 16,18,19,
			// 底面
			20,21,22, 20,22,23,
		};

		create_com_buffers(device, vertices, 24, indices, 36);
	}

	//円柱
	//{
	//	constexpr int slice_count = 32; // 円周の分割数
	//	constexpr float radius = 0.5f;
	//	constexpr float half_height = 0.5f;

	//	std::vector<vertex> vertices;
	//	std::vector<uint32_t> indices;

	//	// 底面中心
	//	vertices.push_back({ {0.0f, -half_height, 0.0f}, {0.0f, -1.0f, 0.0f} });
	//	for (int i = 0; i <= slice_count; ++i)
	//	{
	//		float theta = i * DirectX::XM_2PI / slice_count;
	//		float x = radius * cosf(theta);
	//		float z = radius * sinf(theta);
	//		vertices.push_back({ {x, -half_height, z}, {0.0f, -1.0f, 0.0f} });
	//	}

	//	// 天面中心
	//	uint32_t top_center_index = static_cast<uint32_t>(vertices.size());
	//	vertices.push_back({ {0.0f, +half_height, 0.0f}, {0.0f, +1.0f, 0.0f} });
	//	for (int i = 0; i <= slice_count; ++i)
	//	{
	//		float theta = i * DirectX::XM_2PI / slice_count;
	//		float x = radius * cosf(theta);
	//		float z = radius * sinf(theta);
	//		vertices.push_back({ {x, +half_height, z}, {0.0f, +1.0f, 0.0f} });
	//	}

	//	// 側面
	//	uint32_t side_start_index = static_cast<uint32_t>(vertices.size());
	//	for (int i = 0; i <= slice_count; ++i)
	//	{
	//		float theta = i * DirectX::XM_2PI / slice_count;
	//		float x = radius * cosf(theta);
	//		float z = radius * sinf(theta);
	//		DirectX::XMFLOAT3 normal = { x, 0.0f, z };
	//		float length = sqrtf(x * x + z * z);
	//		normal.x /= length;
	//		normal.z /= length;

	//		vertices.push_back({ {x, -half_height, z}, normal });
	//		vertices.push_back({ {x, +half_height, z}, normal });
	//	}

	//	// 底面インデックス
	//	for (int i = 1; i <= slice_count; ++i)
	//	{
	//		indices.push_back(0);
	//		indices.push_back(i);
	//		indices.push_back(i + 1);
	//	}

	//	// 天面インデックス
	//	uint32_t top_base_index = top_center_index + 1;
	//	for (int i = 0; i < slice_count; ++i)
	//	{
	//		indices.push_back(top_center_index);
	//		indices.push_back(top_base_index + i + 1);
	//		indices.push_back(top_base_index + i);
	//	}

	//	// 側面インデックス
	//	for (int i = 0; i < slice_count; ++i)
	//	{
	//		uint32_t base = side_start_index + i * 2;
	//		indices.push_back(base);
	//		indices.push_back(base + 1);
	//		indices.push_back(base + 3);

	//		indices.push_back(base);
	//		indices.push_back(base + 3);
	//		indices.push_back(base + 2);
	//	}

	//	create_com_buffers(device, vertices.data(), vertices.size(), indices.data(), indices.size());
	//}

	//球
	//{
	//	constexpr float radius = 0.5f;
	//	constexpr int slice_count = 32; // 経線分割数（縦）
	//	constexpr int stack_count = 16; // 緯線分割数（横）

	//	std::vector<vertex> vertices;
	//	std::vector<uint32_t> indices;

	//	// 頂点生成
	//	for (int i = 0; i <= stack_count; ++i)
	//	{
	//		float phi = DirectX::XM_PI * i / stack_count; // 緯度角 [0, π]
	//		float y = cosf(phi);
	//		float r = sinf(phi);

	//		for (int j = 0; j <= slice_count; ++j)
	//		{
	//			float theta = DirectX::XM_2PI * j / slice_count; // 経度角 [0, 2π]
	//			float x = r * cosf(theta);
	//			float z = r * sinf(theta);

	//			DirectX::XMFLOAT3 normal = { x, y, z };
	//			DirectX::XMFLOAT3 position = {
	//				radius * x,
	//				radius * y,
	//				radius * z
	//			};
	//			vertices.push_back({ position, normal });
	//		}
	//	}

	//	// インデックス生成
	//	for (int i = 0; i < stack_count; ++i)
	//	{
	//		for (int j = 0; j < slice_count; ++j)
	//		{
	//			uint32_t a = (i) * (slice_count + 1) + j;
	//			uint32_t b = (i) * (slice_count + 1) + (j + 1);
	//			uint32_t c = (i + 1) * (slice_count + 1) + j;
	//			uint32_t d = (i + 1) * (slice_count + 1) + (j + 1);
	//			

	//			// 三角形1 (a, b, c)
	//			indices.push_back(a);
	//			indices.push_back(b);
	//			indices.push_back(c);

	//			// 三角形2 (b, d, c)
	//			indices.push_back(b);
	//			indices.push_back(d);
	//			indices.push_back(c);
	//		}
	//	}

	//	// バッファ作成
	//	create_com_buffers(device, vertices.data(), vertices.size(), indices.data(), indices.size());
	//}

	//カプセル
	//{
	//	constexpr float radius = 0.5f;
	//	constexpr float cylinder_height = 1.0f;
	//	constexpr int slice_count = 32;
	//	constexpr int stack_count_half_sphere = 8;

	//	std::vector<vertex> vertices;
	//	std::vector<uint32_t> indices;

	//	// ========================
	//	// 1. 下半球
	//	// ========================
	//	for (int i = 0; i <= stack_count_half_sphere; ++i)
	//	{
	//		float phi = DirectX::XM_PIDIV2 * i / stack_count_half_sphere; // [0, π/2]
	//		float y = -cosf(phi);
	//		float r = sinf(phi);
	//		for (int j = 0; j <= slice_count; ++j)
	//		{
	//			float theta = DirectX::XM_2PI * j / slice_count;
	//			float x = r * cosf(theta);
	//			float z = r * sinf(theta);
	//			DirectX::XMFLOAT3 n = { x, y, z };
	//			DirectX::XMFLOAT3 p = {
	//				radius * x,
	//				radius * y - cylinder_height / 2, // オフセット
	//				radius * z
	//			};
	//			vertices.push_back({ p, n });
	//		}
	//	}

	//	// ========================
	//	// 2. 円柱
	//	// ========================
	//	for (int i = 0; i <= 1; ++i)
	//	{
	//		float y = (i == 0 ? -0.5f : +0.5f); // -h/2, +h/2
	//		for (int j = 0; j <= slice_count; ++j)
	//		{
	//			float theta = DirectX::XM_2PI * j / slice_count;
	//			float x = cosf(theta);
	//			float z = sinf(theta);
	//			DirectX::XMFLOAT3 n = { x, 0.0f, z };
	//			DirectX::XMFLOAT3 p = {
	//				radius * x,
	//				y,
	//				radius * z
	//			};
	//			vertices.push_back({ p, n });
	//		}
	//	}
	//	uint32_t base_cylinder = static_cast<uint32_t>(vertices.size()) - (slice_count + 1) * 2;

	//	// ========================
	//	// 3. 上半球
	//	// ========================
	//	for (int i = 0; i <= stack_count_half_sphere; ++i)
	//	{
	//		float phi = DirectX::XM_PIDIV2 * i / stack_count_half_sphere; // [0, π/2]
	//		float y = sinf(phi);
	//		float r = cosf(phi);
	//		for (int j = 0; j <= slice_count; ++j)
	//		{
	//			float theta = DirectX::XM_2PI * j / slice_count;
	//			float x = r * cosf(theta);
	//			float z = r * sinf(theta);
	//			DirectX::XMFLOAT3 n = { x, y, z };
	//			DirectX::XMFLOAT3 p = {
	//				radius * x,
	//				radius * y + cylinder_height / 2,
	//				radius * z
	//			};
	//			vertices.push_back({ p, n });
	//		}
	//	}

	//	// ========================
	//	// インデックス（下半球）
	//	// ========================
	//	int ring = slice_count + 1;
	//	for (int i = 0; i < stack_count_half_sphere; ++i)
	//	{
	//		for (int j = 0; j < slice_count; ++j)
	//		{
	//			uint32_t a = i * ring + j;
	//			uint32_t b = (i + 1) * ring + j;
	//			uint32_t c = (i + 1) * ring + j + 1;
	//			uint32_t d = i * ring + j + 1;

	//			indices.push_back(a); indices.push_back(b); indices.push_back(c);
	//			indices.push_back(a); indices.push_back(c); indices.push_back(d);
	//		}
	//	}

	//	// ========================
	//	// インデックス（円柱）
	//	// ========================
	//	uint32_t offset = (stack_count_half_sphere + 1) * (slice_count + 1);
	//	for (int j = 0; j < slice_count; ++j)
	//	{
	//		uint32_t a = offset + j;
	//		uint32_t b = offset + j + slice_count + 1;
	//		uint32_t c = offset + j + slice_count + 2;
	//		uint32_t d = offset + j + 1;

	//		indices.push_back(a); indices.push_back(b); indices.push_back(c);
	//		indices.push_back(a); indices.push_back(c); indices.push_back(d);
	//	}

	//	// ========================
	//	// インデックス（上半球）
	//	// ========================
	//	uint32_t offset2 = offset + (slice_count + 1) * 2;
	//	for (int i = 0; i < stack_count_half_sphere; ++i)
	//	{
	//		for (int j = 0; j < slice_count; ++j)
	//		{
	//			uint32_t a = offset2 + i * ring + j;
	//			uint32_t b = offset2 + (i + 1) * ring + j;
	//			uint32_t c = offset2 + (i + 1) * ring + j + 1;
	//			uint32_t d = offset2 + i * ring + j + 1;

	//			indices.push_back(a); indices.push_back(b); indices.push_back(c);
	//			indices.push_back(a); indices.push_back(c); indices.push_back(d);
	//		}
	//	}

	//	// ========================
	//	// バッファ作成
	//	// ========================
	//	create_com_buffers(device, vertices.data(), vertices.size(), indices.data(), indices.size());

	//}

	HRESULT hr{ S_OK };

	D3D11_INPUT_ELEMENT_DESC input_element_desc[]
	{
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
			D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
			D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
	};
	create_vs_from_cso(device, "geometric_primitive_vs.cso", vertex_shader.GetAddressOf(),
		input_layout.GetAddressOf(), input_element_desc, ARRAYSIZE(input_element_desc));
	create_ps_from_cso(device, "geometric_primitive_ps.cso", pixel_shader.GetAddressOf());

	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = sizeof(constants);
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

void geometric_primitive::create_com_buffers(ID3D11Device* device, vertex* vertices, size_t vertex_count,
	uint32_t* indices, size_t index_count)
{
	HRESULT hr{ S_OK };

	D3D11_BUFFER_DESC buffer_desc{};
	D3D11_SUBRESOURCE_DATA subresource_data{};
	buffer_desc.ByteWidth = static_cast<UINT>(sizeof(vertex) * vertex_count);
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffer_desc.CPUAccessFlags = 0;
	buffer_desc.MiscFlags = 0;
	buffer_desc.StructureByteStride = 0;
	subresource_data.pSysMem = vertices;
	subresource_data.SysMemPitch = 0;
	subresource_data.SysMemSlicePitch = 0;
	hr = device->CreateBuffer(&buffer_desc, &subresource_data, vertex_buffer.ReleaseAndGetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	buffer_desc.ByteWidth = static_cast<UINT>(sizeof(uint32_t) * index_count);
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	subresource_data.pSysMem = indices;
	hr = device->CreateBuffer(&buffer_desc, &subresource_data, index_buffer.ReleaseAndGetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

void geometric_primitive::render(ID3D11DeviceContext* immediate_context,
	const DirectX::XMFLOAT4X4& world, const DirectX::XMFLOAT4& material_color)
{
	uint32_t stride{ sizeof(vertex) };
	uint32_t offset{ 0 };
	immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);
	immediate_context->IASetIndexBuffer(index_buffer.Get(), DXGI_FORMAT_R32_UINT, 0);
	immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	immediate_context->IASetInputLayout(input_layout.Get());

	immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
	immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);;

	constants data{ world, material_color };
	immediate_context->UpdateSubresource(constant_buffer.Get(), 0, 0, &data, 0, 0);
	immediate_context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

	D3D11_BUFFER_DESC buffer_desc{};
	index_buffer->GetDesc(&buffer_desc);
	immediate_context->DrawIndexed(buffer_desc.ByteWidth / sizeof(uint32_t), 0, 0);
}