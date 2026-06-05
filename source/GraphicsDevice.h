#pragma once
#include <memory>
#include <string>

namespace MyLib {

    struct Vector3 {
        float x, y, z;
    };

    class GraphicsDevice {
    public:
        GraphicsDevice();
        ~GraphicsDevice();

        GraphicsDevice(const GraphicsDevice&) = delete;
        GraphicsDevice& operator=(const GraphicsDevice&) = delete;

        bool Initialize(void* hwnd, int width, int height);
        void Finalize();

        void BeginFrame(float clearColorR, float clearColorG, float clearColorB);
        void EndFrame();

        void SetCamera(const Vector3& eyePosition, const Vector3& focusPosition, const Vector3& upDirection);
        void SetDirectionalLight(const Vector3& lightDirection, const Vector3& lightColor);

        void DrawStaticModel(const std::string& filePath, const Vector3& position, const Vector3& rotation, const Vector3& scale);
        void DrawSkinnedModel(const std::string& filePath, const Vector3& position, const Vector3& rotation, const Vector3& scale);

        // 【新規追加】アニメーション指定付きの描画API
        void DrawSkinnedModelWithAnim(const std::string& filePath, const Vector3& position, const Vector3& rotation, const Vector3& scale, const std::string& animName, float animTime);

    private:
        class Impl;
        std::unique_ptr<Impl> pImpl;
    };

} // namespace MyLib