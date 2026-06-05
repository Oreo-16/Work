#include "GraphicsDevice.h"

#include <Windows.h>
#include <d3d11.h>
#include <wrl.h>
#include <stdexcept>
#include <unordered_map>
#include <directxmath.h> 

#include "framework.h"
#include "framebuffer.h"
#include "fullscreen_quad.h"
#include "static_mesh.h"
#include "skinned_mesh.h"

using namespace Microsoft::WRL;
using namespace DirectX;

namespace MyLib {

    namespace {
        std::wstring ToWideString(const std::string& str) {
            if (str.empty()) return std::wstring();
            int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
            std::wstring wstrTo(size_needed, 0);
            MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
            return wstrTo;
        }

        __declspec(align(16)) struct SceneConstants {
            XMMATRIX viewProjection;
            XMFLOAT4 lightDirection;
            XMFLOAT4 cameraPosition;
            XMFLOAT4 lightColor;
        };
    }

    class GraphicsDevice::Impl {
    public:
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        ComPtr<IDXGISwapChain> swapChain;
        ComPtr<ID3D11RenderTargetView> renderTargetView;
        ComPtr<ID3D11DepthStencilView> depthStencilView;

        ComPtr<ID3D11SamplerState> samplerStateLinear;
        ComPtr<ID3D11SamplerState> samplerStatePoint;

        ComPtr<ID3D11Buffer> sceneConstantBuffer;
        SceneConstants sceneConstantsData = {};

        std::unique_ptr<framebuffer> hdrBuffer;
        std::unique_ptr<fullscreen_quad> postProcessQuad;

        std::unordered_map<std::string, std::unique_ptr<static_mesh>> staticMeshes;
        std::unordered_map<std::string, std::unique_ptr<skinned_mesh>> skinnedMeshes;

        int screenWidth = 1280;
        int screenHeight = 720;

        bool Initialize(HWND hwnd, int width, int height) {
            HRESULT hr = S_OK;
            screenWidth = width;
            screenHeight = height;

            DXGI_SWAP_CHAIN_DESC sd = {};
            sd.BufferCount = 1;
            sd.BufferDesc.Width = width;
            sd.BufferDesc.Height = height;
            sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            sd.BufferDesc.RefreshRate.Numerator = 60;
            sd.BufferDesc.RefreshRate.Denominator = 1;
            sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            sd.OutputWindow = hwnd;
            sd.SampleDesc.Count = 1;
            sd.SampleDesc.Quality = 0;
            sd.Windowed = TRUE;

            UINT createDeviceFlags = 0;
#if defined(_DEBUG)
            createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

            hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
                nullptr, 0, D3D11_SDK_VERSION, &sd, swapChain.GetAddressOf(), device.GetAddressOf(), nullptr, context.GetAddressOf());
            if (FAILED(hr)) return false;

            ComPtr<ID3D11Texture2D> backBuffer;
            hr = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(backBuffer.GetAddressOf()));
            if (FAILED(hr)) return false;

            hr = device->CreateRenderTargetView(backBuffer.Get(), nullptr, renderTargetView.GetAddressOf());
            if (FAILED(hr)) return false;

            D3D11_TEXTURE2D_DESC depthDesc = {};
            depthDesc.Width = width;
            depthDesc.Height = height;
            depthDesc.MipLevels = 1;
            depthDesc.ArraySize = 1;
            depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
            depthDesc.SampleDesc.Count = 1;
            depthDesc.SampleDesc.Quality = 0;
            depthDesc.Usage = D3D11_USAGE_DEFAULT;
            depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

            ComPtr<ID3D11Texture2D> depthBuffer;
            hr = device->CreateTexture2D(&depthDesc, nullptr, depthBuffer.GetAddressOf());
            if (FAILED(hr)) return false;

            hr = device->CreateDepthStencilView(depthBuffer.Get(), nullptr, depthStencilView.GetAddressOf());
            if (FAILED(hr)) return false;

            D3D11_SAMPLER_DESC samplerDescLinear = {};
            samplerDescLinear.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            samplerDescLinear.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
            samplerDescLinear.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
            samplerDescLinear.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
            hr = device->CreateSamplerState(&samplerDescLinear, samplerStateLinear.GetAddressOf());
            if (FAILED(hr)) return false;

            D3D11_SAMPLER_DESC samplerDescPoint = {};
            samplerDescPoint.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
            samplerDescPoint.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
            samplerDescPoint.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
            samplerDescPoint.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
            hr = device->CreateSamplerState(&samplerDescPoint, samplerStatePoint.GetAddressOf());
            if (FAILED(hr)) return false;

            D3D11_BUFFER_DESC cbDesc = {};
            cbDesc.ByteWidth = sizeof(SceneConstants);
            cbDesc.Usage = D3D11_USAGE_DEFAULT;
            cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            hr = device->CreateBuffer(&cbDesc, nullptr, sceneConstantBuffer.GetAddressOf());
            if (FAILED(hr)) return false;

            hdrBuffer = std::make_unique<framebuffer>(device.Get(), width, height);
            postProcessQuad = std::make_unique<fullscreen_quad>(device.Get());

            sceneConstantsData.lightDirection = { 0.5f, -1.0f, 0.5f, 0.0f };
            sceneConstantsData.lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
            sceneConstantsData.viewProjection = XMMatrixIdentity();

            return true;
        }

        void BeginFrame(float r, float g, float b) {
            hdrBuffer->clear(context.Get(), r, g, b, 1.0f);
            hdrBuffer->activate(context.Get());
            context->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

            context->UpdateSubresource(sceneConstantBuffer.Get(), 0, nullptr, &sceneConstantsData, 0, 0);

            ID3D11Buffer* cbs[] = { sceneConstantBuffer.Get() };
            context->VSSetConstantBuffers(1, 1, cbs);
            context->PSSetConstantBuffers(1, 1, cbs);
        }

        void EndFrame() {
            ID3D11RenderTargetView* rtv[] = { renderTargetView.Get() };
            context->OMSetRenderTargets(1, rtv, depthStencilView.Get());

            ID3D11ShaderResourceView* srvs[] = { hdrBuffer->shader_resource_views[0].Get() };
            postProcessQuad->blit(context.Get(), srvs, 0, 1, nullptr);

            ID3D11ShaderResourceView* nullSrvs[] = { nullptr };
            context->PSSetShaderResources(0, 1, nullSrvs);

            swapChain->Present(1, 0);
        }

        void SetCamera(const Vector3& eye, const Vector3& focus, const Vector3& up) {
            XMVECTOR eyeVec = XMVectorSet(eye.x, eye.y, eye.z, 1.0f);
            XMVECTOR focusVec = XMVectorSet(focus.x, focus.y, focus.z, 1.0f);
            XMVECTOR upVec = XMVectorSet(up.x, up.y, up.z, 0.0f);

            XMMATRIX view = XMMatrixLookAtLH(eyeVec, focusVec, upVec);

            float aspect = static_cast<float>(screenWidth) / static_cast<float>(screenHeight);
            XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspect, 0.1f, 1000.0f);

            sceneConstantsData.viewProjection = view * proj;
            XMStoreFloat4(&sceneConstantsData.cameraPosition, eyeVec);
        }

        void SetDirectionalLight(const Vector3& dir, const Vector3& color) {
            sceneConstantsData.lightDirection = { dir.x, dir.y, dir.z, 0.0f };
            sceneConstantsData.lightColor = { color.x, color.y, color.z, 1.0f };
        }

        void DrawStaticModel(const std::string& filePath, const Vector3& pos, const Vector3& rot, const Vector3& scale) {
            if (staticMeshes.find(filePath) == staticMeshes.end()) {
                std::wstring widePath = ToWideString(filePath);
                staticMeshes[filePath] = std::make_unique<static_mesh>(device.Get(), widePath.c_str());
            }
        }

        void DrawSkinnedModel(const std::string& filePath, const Vector3& pos, const Vector3& rot, const Vector3& scale) {
            if (skinnedMeshes.find(filePath) == skinnedMeshes.end()) {
                skinnedMeshes[filePath] = std::make_unique<skinned_mesh>(device.Get(), filePath.c_str());
            }

            XMMATRIX S = XMMatrixScaling(scale.x, scale.y, scale.z);
            XMMATRIX R = XMMatrixRotationRollPitchYaw(XMConvertToRadians(rot.x), XMConvertToRadians(rot.y), XMConvertToRadians(rot.z));
            XMMATRIX T = XMMatrixTranslation(pos.x, pos.y, pos.z);
            XMMATRIX world = S * R * T;
            XMFLOAT4X4 worldFloat4x4;
            XMStoreFloat4x4(&worldFloat4x4, world);
            XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

            skinnedMeshes[filePath]->render(context.Get(), worldFloat4x4, color, nullptr);
        }

        void DrawSkinnedModelWithAnim(const std::string& filePath, const Vector3& pos, const Vector3& rot, const Vector3& scale, const std::string& animName, float animTime) {
            if (skinnedMeshes.find(filePath) == skinnedMeshes.end()) {
                skinnedMeshes[filePath] = std::make_unique<skinned_mesh>(device.Get(), filePath.c_str());
            }

            XMMATRIX S = XMMatrixScaling(scale.x, scale.y, scale.z);
            XMMATRIX R = XMMatrixRotationRollPitchYaw(XMConvertToRadians(rot.x), XMConvertToRadians(rot.y), XMConvertToRadians(rot.z));
            XMMATRIX T = XMMatrixTranslation(pos.x, pos.y, pos.z);
            XMMATRIX world = S * R * T;
            XMFLOAT4X4 worldFloat4x4;
            XMStoreFloat4x4(&worldFloat4x4, world);
            XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

            animation::keyframe currentKeyframe;
            bool foundAnim = false;

            // 【最強の修正】完全一致(==)を捨て、部分一致(find)で検索する！
            for (auto& clip : skinnedMeshes[filePath]->animation_clips) {
                if (clip.name.find(animName) != std::string::npos) {
                    foundAnim = true;

                    size_t frameCount = clip.sequence.size();
                    if (frameCount > 0) {
                        float rate = clip.sampling_rate > 0.0f ? clip.sampling_rate : 60.0f;
                        size_t frameIndex = static_cast<size_t>(animTime * rate) % frameCount;
                        currentKeyframe = clip.sequence[frameIndex];

                        // 【デバッグ追加】実際に動いているフレーム数を毎フレーム出力ウィンドウに連射する
                        char debugMsg[256];
                        sprintf_s(debugMsg, "Playing: [%s] Frame: %zu / %zu\n", animName.c_str(), frameIndex, frameCount);
                        OutputDebugStringA(debugMsg);
                    }
                    break;
                }
            }

            // 見つからなかった場合は出力ウィンドウに強烈な警告を出す
            if (!foundAnim) {
                OutputDebugStringA(("ERROR: Animation NOT FOUND -> " + animName + "\n").c_str());
            }

            skinnedMeshes[filePath]->render(context.Get(), worldFloat4x4, color, foundAnim ? &currentKeyframe : nullptr);
        }
    };

    // =======================================================
    // ラッパー関数の実装
    // =======================================================
    GraphicsDevice::GraphicsDevice() : pImpl(std::make_unique<Impl>()) {}
    GraphicsDevice::~GraphicsDevice() = default;

    bool GraphicsDevice::Initialize(void* hwnd, int width, int height) { return pImpl->Initialize(static_cast<HWND>(hwnd), width, height); }
    void GraphicsDevice::Finalize() {}
    void GraphicsDevice::BeginFrame(float r, float g, float b) { pImpl->BeginFrame(r, g, b); }
    void GraphicsDevice::EndFrame() { pImpl->EndFrame(); }
    void GraphicsDevice::SetCamera(const Vector3& e, const Vector3& f, const Vector3& u) { pImpl->SetCamera(e, f, u); }
    void GraphicsDevice::SetDirectionalLight(const Vector3& d, const Vector3& c) { pImpl->SetDirectionalLight(d, c); }
    void GraphicsDevice::DrawStaticModel(const std::string& fp, const Vector3& p, const Vector3& r, const Vector3& s) { pImpl->DrawStaticModel(fp, p, r, s); }
    void GraphicsDevice::DrawSkinnedModel(const std::string& fp, const Vector3& p, const Vector3& r, const Vector3& s) { pImpl->DrawSkinnedModel(fp, p, r, s); }
    void GraphicsDevice::DrawSkinnedModelWithAnim(const std::string& fp, const Vector3& p, const Vector3& r, const Vector3& s, const std::string& animName, float animTime) { pImpl->DrawSkinnedModelWithAnim(fp, p, r, s, animName, animTime); }

} // namespace MyLib