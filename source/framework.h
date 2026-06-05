#pragma once
#include <windows.h>
#include <memory>
#include <string>
#include "GraphicsDevice.h" 

constexpr const wchar_t* APPLICATION_NAME = L"BentoShopSim";
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;

// 【新規追加】キャラクターの状態（ステート）を定義
enum class PlayerState {
    Idle,   // 待機
    Run     // 走り
};

class framework {
public:
    framework(HWND hwnd);
    ~framework();
    int run();
    LRESULT handle_message(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

private:
    bool initialize();
    void update(float elapsed_time);
    void render(float elapsed_time);

private:
    HWND hwnd;
    std::unique_ptr<MyLib::GraphicsDevice> graphics;

    MyLib::Vector3 characterPos = { 0.0f, 0.0f, 0.0f };
    MyLib::Vector3 characterRot = { 0.0f, 0.0f, 0.0f };
    float moveSpeed = 5.0f;

    // 【新規追加】ステートとアニメーション時間
    PlayerState currentState = PlayerState::Idle;
    float currentAnimTime = 0.0f;
    std::string currentAnimName = "NIC_Idle";

    float cameraYaw = 0.0f;
    float cameraPitch = 0.2f;
    float cameraDistance = 8.0f;

    POINT lastMousePos = { 0, 0 };
    bool isRMouseDown = false;
};