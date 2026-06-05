#include "framework.h"
#include <cmath> // 三角関数(sin, cos)用
#include <algorithm> // std::clamp用

framework::framework(HWND hwnd) : hwnd(hwnd) {}

framework::~framework() {}

// ==========================================
// ウィンドウメッセージ（マウス入力の取得）
// ==========================================
LRESULT framework::handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
    case WM_RBUTTONDOWN: // 右クリック開始
        isRMouseDown = true;
        GetCursorPos(&lastMousePos);
        SetCapture(hwnd); // マウスが画面外に出ても入力を取る
        break;

    case WM_RBUTTONUP: // 右クリック終了
        isRMouseDown = false;
        ReleaseCapture();
        break;

    case WM_MOUSEMOVE: // マウス移動によるカメラ旋回
        if (isRMouseDown) {
            POINT currentPos;
            GetCursorPos(&currentPos);

            // マウスの移動量を計算
            float deltaX = static_cast<float>(currentPos.x - lastMousePos.x);
            float deltaY = static_cast<float>(currentPos.y - lastMousePos.y);

            // カメラの角度を更新（感度0.005f）
            cameraYaw += deltaX * 0.005f;
            cameraPitch += deltaY * 0.005f;

            // ピッチ角の制限（真上や真下を向きすぎないようにする）
            // -1.5f(約-85度) ～ 1.5f(約85度)
            cameraPitch = std::clamp(cameraPitch, -1.5f, 1.5f);

            lastMousePos = currentPos;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wparam, lparam);
    }
    return 0;
}

int framework::run() {
    if (!initialize()) return 0;
    MSG msg = {};

    // ※今回は正確な時間取得を省略し、固定フレームレート(60FPS)で回します
    // プロの現場では QueryPerformanceCounter 等を使います
    float elapsed_time = 1.0f / 60.0f;

    while (WM_QUIT != msg.message) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else {
            update(elapsed_time);
            render(elapsed_time);
        }
    }
    return static_cast<int>(msg.wParam);
}

bool framework::initialize() {
    graphics = std::make_unique<MyLib::GraphicsDevice>();
    if (!graphics->Initialize(hwnd, SCREEN_WIDTH, SCREEN_HEIGHT)) {
        return false;
    }
    return true;
}

// ==========================================
// ゲームロジックの更新（アクションゲームの心臓部）
// ==========================================
void framework::update(float elapsed_time) {
    MyLib::Vector3 camForward = { sinf(cameraYaw), 0.0f, cosf(cameraYaw) };
    MyLib::Vector3 camRight = { cosf(cameraYaw), 0.0f, -sinf(cameraYaw) };

    MyLib::Vector3 moveInput = { 0.0f, 0.0f, 0.0f };
    if (GetAsyncKeyState('W') & 0x8000) { moveInput.x += camForward.x; moveInput.z += camForward.z; }
    if (GetAsyncKeyState('S') & 0x8000) { moveInput.x -= camForward.x; moveInput.z -= camForward.z; }
    if (GetAsyncKeyState('D') & 0x8000) { moveInput.x += camRight.x;   moveInput.z += camRight.z; }
    if (GetAsyncKeyState('A') & 0x8000) { moveInput.x -= camRight.x;   moveInput.z -= camRight.z; }

    currentAnimTime += elapsed_time;

    float lengthSq = moveInput.x * moveInput.x + moveInput.z * moveInput.z;
    if (lengthSq > 0.0f) {
        float length = sqrtf(lengthSq);
        moveInput.x /= length;
        moveInput.z /= length;

        characterPos.x += moveInput.x * moveSpeed * elapsed_time;
        characterPos.z += moveInput.z * moveSpeed * elapsed_time;

        float targetAngle = atan2f(moveInput.x, moveInput.z);
        characterRot.y = targetAngle * (180.0f / 3.14159265f);

        if (currentState != PlayerState::Run) {
            currentState = PlayerState::Run;
            currentAnimName = "NIC_Fwd_Run";
            currentAnimTime = 0.0f;
        }
    }
    else {
        if (currentState != PlayerState::Idle) {
            currentState = PlayerState::Idle;
            currentAnimName = "NIC_Idle";
            currentAnimTime = 0.0f;
        }
    }

    // --- 【重要追加】デバッグ：現在の状態をタイトルバーに表示 ---
    char title[256];
    sprintf_s(title, "BentoShopSim | Anim: %s | Time: %.2f", currentAnimName.c_str(), currentAnimTime);
    SetWindowTextA(hwnd, title);
}

// ==========================================
// 描画処理（TPSカメラの適用）
// ==========================================
void framework::render(float elapsed_time) {
    if (!graphics) return;
    graphics->BeginFrame(0.0f, 0.2f, 0.4f);

    MyLib::Vector3 focus = { characterPos.x, characterPos.y + 1.0f, characterPos.z };
    float horizontalDistance = cameraDistance * cosf(cameraPitch);
    float verticalDistance = cameraDistance * sinf(cameraPitch);
    MyLib::Vector3 eye = { focus.x - horizontalDistance * sinf(cameraYaw), focus.y + verticalDistance, focus.z - horizontalDistance * cosf(cameraYaw) };
    graphics->SetCamera(eye, focus, { 0.0f, 1.0f, 0.0f });

    graphics->SetDirectionalLight({ 1.0f, -1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f });

    MyLib::Vector3 scale = { 0.01f, 0.01f, 0.01f };

    // 【修正】新しく作ったアニメーション対応の描画関数を呼ぶ
    graphics->DrawSkinnedModelWithAnim("./resources/nico.fbx", characterPos, characterRot, scale, currentAnimName, currentAnimTime);

    graphics->EndFrame();
}