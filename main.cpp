#include "GameScene.h"
#include "KamataEngine.h"
#include <Windows.h>

using namespace KamataEngine;

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// エンジンの初期化（ウィンドウタイトルは好きな名前に変えてOK）
	KamataEngine::Initialize(L"3DShooter");

	// DirectX基盤
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// ゲームシーンの生成と初期化
	GameScene* gameScene = new GameScene();
	gameScene->Initialize();

	// メインループ
	while (true) {
		// エンジンの更新（ウィンドウを閉じたときなどに true が返る）
		if (KamataEngine::Update()) {
			break;
		}

		// ゲームシーンの更新
		gameScene->Update();

		// 描画開始
		dxCommon->PreDraw();

		// ゲームシーンの描画
		gameScene->Draw();

		// 描画終了
		dxCommon->PostDraw();
	}

	// 後始末
	delete gameScene;
	KamataEngine::Finalize();

	return 0;
}