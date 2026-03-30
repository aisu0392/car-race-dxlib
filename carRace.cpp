#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "DxLib.h"
#include <stdlib.h>


// 車の画像を管理する定数と配列
enum { RED, YELLOW, BLUE, TRUCK };
const int CAR_MAX = 4;
int imgCar[CAR_MAX];
const int CAR_W[CAR_MAX] = { 32, 26, 26, 40 };
const int CAR_H[CAR_MAX] = { 48, 48, 48, 100 };

// 車を表示する関数
void drawCar(int x, int y, int type)
{
	DrawGraph(x - CAR_W[type] / 2, y - CAR_H[type] / 2, imgCar[type], TRUE);
}

// 影を付けた文字列を表示する関数
void drawText(int x, int y, int col, const char* txt, int val, int siz)
{
	SetFontSize(siz); // 文字の大きさを指定
	DrawFormatString(x + 2, y + 2, 0x000000, txt, val); // 影を描画
	DrawFormatString(x, y, col, txt, val); // 文字列を描画
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	// 変数
	const int WIDTH = 720, HEIGHT = 640; // ウィンドウの幅と高さのピクセル数

	SetWindowText("カーレース"); // ウィンドウのタイトル
	SetGraphMode(WIDTH, HEIGHT, 32); // ウィンドウの大きさとカラービット数の指定
	ChangeWindowMode(TRUE); // ウィンドウモードで起動
	if (DxLib_Init() == -1) return -1; // ライブラリの初期化エラーが起きたら終了
	SetBackgroundColor(0, 0, 0); // 背景色を黒に指定
	SetDrawScreen(DX_SCREEN_BACK); // 描画面を裏画面にする

	int bgY = 0; // 道路をスクロールさせるための変数
	int imgBG = LoadGraph("image/bg.png"); // 背景の画像を読み込む

// 車の画像を配列に読み込む
	imgCar[RED] = LoadGraph("image/car_red.png");
	imgCar[YELLOW] = LoadGraph("image/car_yellow.png");
	imgCar[BLUE] = LoadGraph("image/car_blue.png");
	imgCar[TRUCK] = LoadGraph("image/truck.png");

	// プレイヤーの車用の変数
	int playerX = WIDTH / 2; // プレイヤーの車のX座標
	int playerY = HEIGHT / 2; // プレイヤーの車のY座標
	int playerType = RED; // プレイヤーの車の種類（赤い車）
	int mutekiTimer = 0; // 無敵時間の残りフレーム数

	// コンピューターが動かす車用の配列
	const int COM_MAX = 8; // コンピューターの車の最大数
	int computerX[COM_MAX], computerY[COM_MAX], computerType[COM_MAX], computerFlag[COM_MAX]; // コンピューターの車のX座標、Y座標、種類、フラグの配列
	for (int i = 0; i < COM_MAX; i++) // 初期値の代入
	{
		computerX[i] = rand() % 180 + 270; // コンピューターの車のX座標（270～450のランダムな値）
		computerY[i] = -100; // コンピューターの車のY座標（画面外からスタート）
		computerType[i] = YELLOW + rand() % 3; // コンピューターの車の種類（黄色い車）
		computerFlag[i] = 0; // コンピューターの車を追い越したかどうかのフラグ
	}

	// スコアとハイスコアを代入する変数
	int score = 0; // スコア
	int highScore = 5000; // ハイスコア
	FILE* fp = fopen("hiscore_dat.txt", "r"); // ハイスコアを保存するファイルを読み込み
	if (fp != NULL)
	{
		if (fscanf(fp, "%d", &highScore) != 1)
		{
			// 読み込み失敗（ファイルが壊れている等）
			highScore = 5000;
		}
		fclose(fp);
	}
	else
	{
		// ファイルが無い・開けないとき
		highScore = 5000;
	}


	// 燃料アイテム用の変数
	int fuel = 0; // 燃料の量
	int fuelX = WIDTH / 2; // 燃料アイテムのX座標
	int fuelY = 0; // 燃料アイテムのY座標
	int imgFuel = LoadGraph("image/fuel.png"); // 燃料アイテムの画像を読み込む
	const int FUEL_MAX = 1000; // 燃料の最大値（これ以上は増えない）

	// ゲーム進行に関する変数
	enum { TITLE, PLAY, PAUSE, OVER};
	int scene = TITLE;
	int timer = 0;
	int keyP_prev = 0;
	int hitStopTimer = 0;   // ヒットストップ用
	int slowTimer = 0;      // スロー用
	int gameOverType = 0;   // 0:なし 1:衝突 2:燃料切れ
	double slowRate = 1.0;  
	int slowMax = 60; // スローの最大フレーム数
	int isSaved = 0;

	// サウンドの読み込みと音量設定
	int bgm = LoadSoundMem("sound/bgm.mp3"); // BGMの読み込み
	int jin = LoadSoundMem("sound/gameover.mp3"); // ゲームオーバー時のBGMの読み込み
	int seFuel = LoadSoundMem("sound/fuel.mp3"); // 燃料アイテム取得時のSEの読み込み
	int seCrash = LoadSoundMem("sound/crash.mp3"); // 衝突時のSEの読み込み
	ChangeVolumeSoundMem(128, bgm); // BGMの音量を設定
	ChangeVolumeSoundMem(128, jin); // ゲームオーバー時のBGMの音量を設定

	while (1) // メインループ
	{
		// ヒットストップ
		if (hitStopTimer > 0)
		{
			hitStopTimer--;

			if (hitStopTimer == 0 && gameOverType == 1)
			{
				scene = OVER;
				timer = 0;
				StopSoundMem(bgm);
				PlaySoundMem(jin, DX_PLAYTYPE_BACK);
			}

			ScreenFlip();
			WaitTimer(16);
			continue;
		}

		// スロー
		if (slowTimer > 0)
		{
			slowTimer--;

			double t = (double)slowTimer / slowMax;
			slowRate = t * t * t * t;

			if (slowRate < 0.01) slowRate = 0.01;

			if (slowTimer == 0)
			{
				scene = OVER;
				timer = 0;
				StopSoundMem(bgm);
				PlaySoundMem(jin, DX_PLAYTYPE_BACK);
			}
		}
		else
		{
			slowRate = 1.0;
		}

		ClearDrawScreen(); // 画面をクリアする


		// 背景のスクロール処理
		if (scene == PLAY) bgY = (bgY + (int)(10 * slowRate)) % HEIGHT; // プレイ中は背景をスクロール
		DrawGraph(0, bgY - HEIGHT, imgBG, FALSE);
		DrawGraph(0, bgY, imgBG, FALSE);


		// プレイヤーの車を動かす処理
		if (scene == PLAY && slowTimer == 0) // プレイ中にだけ動かす
		{
			GetMousePoint(&playerX, &playerY); // マウスの位置をプレイヤーの車の座標にする
			if (playerX < 260) playerX = 260; // 左端の制限
			if (playerX > 460) playerX = 460; // 右端の制限
			if (playerY < 40) playerY = 40; // 上端の制限
			if (playerY > 600) playerY = 600; // 下端の制限
		}
		if (mutekiTimer == 0 || mutekiTimer % 6 < 3)
		{
			drawCar(playerX, playerY, playerType); // プレイヤーの車を描画
		}

		// Pキーでポーズ切り替え
		int keyP = CheckHitKey(KEY_INPUT_P);

		if (scene == PLAY && keyP == 1 && keyP_prev == 0)
		{
			scene = PAUSE;
		}
		else if (scene == PAUSE && keyP == 1 && keyP_prev == 0)
		{
			scene = PLAY;
		}

		keyP_prev = keyP;

		// コンピューターの車を動かす処理
		for (int i = 0; i < COM_MAX; i++) // コンピューターの車の数だけ繰り返す
		{
			if (scene == PLAY) // プレイ中の車の処理
			{
				computerY[i] = computerY[i] + (int)((1 + i) * slowRate);
				// 画面の下に出たかを判定する
				if (computerY[i] > HEIGHT + 100)
				{
					computerX[i] = rand() % 180 + 270; // 270～450のランダムなX座標
					computerY[i] = -100; // 画面の上からスタート
					computerType[i] = YELLOW + rand() % 3; // 黄色、青、トラックのいずれかをランダムに選ぶ
					computerFlag[i] = 0; // 追い越しフラグをリセット
				}
				// ヒットチェック
				int dx = abs(computerX[i] - playerX); // x軸方向のピクセル数
				int dy = abs(computerY[i] - playerY); // y軸方向のピクセル数
				int wid = CAR_W[playerType] / 2 + CAR_W[computerType[i]] / 2 - 4;
				int hei = CAR_H[playerType] / 2 + CAR_H[computerType[i]] / 2 - 4;
				if (dx < wid && dy < hei && mutekiTimer == 0) // 接触していて、無敵中ではないか
				{
					int col = GetColor(rand() % 256, rand() % 256, rand() % 256); // 重ねる色
					SetDrawBlendMode(DX_BLENDMODE_ADD, 255); // 色を加算する設定
					DrawBox(playerX - CAR_W[playerType] / 2, playerY - CAR_H[playerType] / 2, playerX + CAR_W[playerType] / 2, playerY + CAR_H[playerType] / 2, col, TRUE);
					SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // 通常の描画に戻す
					PlaySoundMem(seCrash, DX_PLAYTYPE_BACK); // 衝突のSEを鳴らす
					fuel -= 100; // 燃料を減らす
					if (fuel <= 0)
					{
						fuel = 0; // 燃料が0未満にならないようにする
						gameOverType = 1; // 衝突によるゲームオーバー
						hitStopTimer = 30; // ヒットストップを30フレームにする約0.5秒停止
					}
					
					mutekiTimer = 40; // 40フレーム無敵にする
				}
				// 追い抜いたかを判定
				if (computerY[i] > playerY && computerFlag[i] == 0)
				{
					computerFlag[i] = 1; // 追い越しのフラグを立てる
					score += 100; // スコアを加算する
					if (score > highScore) highScore = score; // ハイスコアを更新する
				}
			}
			else if (scene == TITLE || scene == OVER) // タイトル画面とゲームオーバー画面での車の動き
			{
				computerY[i] = computerY[i] - 1 - i;
				if (computerY[i] < -100) computerY[i] = HEIGHT + 100;
			}
			drawCar(computerX[i], computerY[i], computerType[i]); // コンピューターの車を描画
		}

		// 燃料アイテムの処理
		if (scene == PLAY && slowTimer == 0) // ゲーム中でけ出現
		{
			fuelY += 4; // 燃料アイテムを下に動かす
			if (fuelY > HEIGHT) fuelY = -100; // 画面の下に出たら上からスタート
			if (abs(fuelX - playerX) < CAR_W[playerType] / 2 + 12 && abs(fuelY - playerY) < CAR_H[playerType] / 2 + 12 && mutekiTimer == 0 && slowTimer == 0)
			{
				fuelX = rand() % 180 + 270; // 270～450のランダムなX座標
				fuelY = -500; // 画面の上からスタート
				fuel += 200; // 燃料を加算する
				if (fuel > FUEL_MAX) fuel = FUEL_MAX; // 燃料の最大値を超えないようにする
				PlaySoundMem(seFuel, DX_PLAYTYPE_BACK); // 燃料アイテム取得のＳＥを鳴らす
			}
			DrawGraph(fuelX - 12, fuelY - 12, imgFuel, TRUE); // 燃料アイテムを描画

		}

		timer++; // タイマーをカウント

		// スロー中は画面を暗くする
		if (slowTimer > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
			DrawBox(0, 0, WIDTH, HEIGHT, 0x000000, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}

		switch (scene) // タイトル、ゲームプレイ、ゲームオーバーの分岐
		{
		case TITLE: // タイトル画面の処理
			drawText(160, 160, 0xffffff, "Car Race", 0, 100); // タイトルの表示
			if (timer % 60 < 30) drawText(210, 400, 0x00ff00, "Click to start.", 0, 40); // 開始の案内を点滅させて表示
			if (GetMouseInput() & MOUSE_INPUT_LEFT) // マウスの左クリックでゲームスタート
			{
				hitStopTimer = 0;   
				slowTimer = 0;      
				gameOverType = 0;   
				playerX = WIDTH / 2; // プレイヤーの車のX座標を初期設定する
				playerY = HEIGHT / 2; // プレイヤーの車のY座標を初期設定する
				mutekiTimer = 0; // 無敵時間をリセットする
				for (int i = 0; i < COM_MAX; i++)
				{
					computerY[i] = HEIGHT + 100; // コンピューターの車を画面の下に配置する
					computerFlag[i] = 0; // 追い越しフラグをリセットする
				}
				fuelX = WIDTH / 2; // 燃料アイテムのX座標を初期設定する
				fuelY = -100; // 燃料アイテムのY座標を初期設定する
				score = 0; // 初期スコアを設定する
				fuel = 1000; // 燃料の初期値を設定する
				isSaved = 0; // セーブできたかのカウントをリセットする
				scene = PLAY; // ゲームプレイのシーンに切り替える
				PlaySoundMem(bgm, DX_PLAYTYPE_LOOP); // BGMをループ再生する
			}
			break;

		case PLAY: // ゲームをプレイする処理
			fuel -= 1; // 燃料を減らす
			if (mutekiTimer > 0) mutekiTimer--; // 無敵時間を1ずつ減らす
			if (fuel < 0) fuel = 0; // 燃料を0にする
			if (fuel <= 0 && gameOverType == 0) // 燃料がなくたったらゲームオーバー
			{
				gameOverType = 2; // 燃料切れによるゲームオーバー
				slowTimer = slowMax;
			}
			break;

		case PAUSE:
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);
			DrawBox(0, 0, WIDTH, HEIGHT, 0x000000, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			drawText(220, 260, 0xffffff, "PAUSE", 0, 80);
			drawText(180, 340, 0x00ff00, "Press P to Resume", 0, 40);
			break;

		case OVER: // ゲームオーバーの処理
			drawText(180, 240, 0xff0000, "GAME OVER", 0, 80); // ゲームオーバーの表示
			if (isSaved == 0)
			{
				FILE* fp = fopen("hiscore_dat.txt", "w");
				if (fp != NULL)
				{
					fprintf(fp, "%d", highScore);
					fclose(fp);
				}
				isSaved = 1;
			}

			if (timer > 60 * 5) scene = TITLE; // 5秒経ったらタイトルに戻る
			break;
		}

		// スコアなどの表示
		drawText(10, 10, 0x00ffff, "SCORE %d", score, 30); // スコアの表示
		drawText(WIDTH - 200, 10, 0xffff00, "HI-SC %d", highScore, 30); // ハイスコアの表示
		int col = 0x00ff00; // 燃料の値を表示るる色
		if (fuel < 400) col = 0xffc000; // 燃料が少ないときはオレンジ色
		if (fuel < 200) col = 0xff0000; // 燃料がされに少ないときは赤色
		drawText(10, HEIGHT - 40, col, "FUEL %d", fuel, 30); // 燃料の表示

		ScreenFlip(); // 裏画面の内容を表画面に反映させる
		WaitTimer(16); // 一定時間待つ
		if (ProcessMessage() == -1) break; // windowsから情報受け取りエラーが起きたら終了
		if (CheckHitKey(KEY_INPUT_ESCAPE) == 1) break; // ESCキーが押されたら終了
	}

	DxLib_End(); // DXライブラリ仕様の終了処理
	return 0; // ソフトの終了
}