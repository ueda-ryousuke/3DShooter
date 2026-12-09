#include "GameScene.h"
#include "KamataEngine.h"
#include "Screen.h"
#include <Windows.h>

using namespace KamataEngine;

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// エンジンの初期化（ウィンドウタイトルは好きな名前に変えてOK）
	KamataEngine::Initialize(L"LE2C_04_ウエダ_リョウスケ_魔法使い無双");
	// KamataEngine::Initialize(L"3DShooter", Screen::kWidth, Screen::kHeight); // ※このエンジンは大きさを渡せなかった

	// 1920x1080 のウィンドウにする（全画面にはしない）
	// エンジンが作ったウィンドウを、あとから広げる（描画は1280x720が引き伸ばされて表示される）
	{
		HWND hwnd = WinApp::GetInstance()->GetHwnd();
		/* 旧：そのまま 1920x1080 にしていた（1920x1080 のモニターだと下がタスクバーに隠れた）
		RECT rect = {0, 0, Screen::kWidth, Screen::kHeight};
		// タイトルバーや枠のぶんを足して、中身（クライアント領域）がちょうど 1920x1080 になるようにする
		AdjustWindowRect(&rect, static_cast<DWORD>(GetWindowLong(hwnd, GWL_STYLE)), FALSE);
		SetWindowPos(hwnd, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top, SWP_NOZORDER);
		*/
		DWORD style = static_cast<DWORD>(GetWindowLong(hwnd, GWL_STYLE));
		// タスクバーを除いた、画面の使える範囲
		RECT work{};
		SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
		// タイトルバーと枠の厚さ
		RECT frame = {0, 0, 0, 0};
		AdjustWindowRect(&frame, style, FALSE);
		const int frameW = frame.right - frame.left;
		const int frameH = frame.bottom - frame.top;
		// 1920x1080 が入らなければ、16:9 のまま入る大きさに縮める
		const int maxW = (work.right - work.left) - frameW;
		const int maxH = (work.bottom - work.top) - frameH;
		int w = Screen::kWidth;
		int h = Screen::kHeight;
		if (w > maxW) {
			w = maxW;
			h = w * 9 / 16;
		}
		if (h > maxH) {
			h = maxH;
			w = h * 16 / 9;
		}
		Screen::kWidth = w; // マウス座標の変換に使うので、実際の大きさを入れておく
		Screen::kHeight = h;
		// 使える範囲の真ん中に置く
		const int x = work.left + ((work.right - work.left) - (w + frameW)) / 2;
		const int y = work.top + ((work.bottom - work.top) - (h + frameH)) / 2;
		SetWindowPos(hwnd, nullptr, x, y, w + frameW, h + frameH, SWP_NOZORDER);
	}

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