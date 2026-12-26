# BatteryInfo

[English](README.md) | [日本語](README.ja.md)

ノートPCのバッテリー健全度・劣化率・充放電状態を一目で確認できる、超軽量・単一EXEのWindows向けバッテリー確認ツールです。

**C++20 ＋ 純 Win32 API / GDI** で完全新規実装しており、Electron・WebView2・.NETランタイム・GDI+・VC++再頒布可能パッケージを一切使用しません。

<img width="562" height="578" alt="image" src="https://github.com/user-attachments/assets/977be3c3-dfc5-4b61-b47e-260279c85f77" />

## 主な特徴

- **約 200 KB の完全単一EXE・展開なし爆速起動**: `/MT` 静的リンクにより、Windows標準DLLのみでどのPCでも即座に起動します。
- **超省メモリ（約 1.8 MB プライベートワーキングセット）**: 純Win32 GDI＋自前アンチエイリアス角丸描画とClearTypeフォントキャッシュにより、モダンな見た目と極小メモリを両立しています。
- **バッテリー劣化率が一目でわかるUI**: 画面最上部に健全度（新品時設計容量比）・劣化率・失われた容量（Wh）・充放電回数（サイクル数）をカラーゲージ付きで大きく表示します。
- **直感的で分かりやすい表現＆追加情報**:
  - `Wh` / `W` / `V` / 推定電流 `A` を分かりやすく表示（詳細な `mWh` / `mW` も併記）
  - 放電時の残り駆動時間・充電時の満充電までの目安時間を算出表示
  - AC接続かつ充電停止中（バッテリー保護動作など）の状態を判別表示
  - 化学種別の正式名称展開、現在のWindows電源プラン、省電力モードON/OFF、複数バッテリー自動検出＆タブ切替に対応
- **Windowsネイティブの快適さ**: Windows 10/11 のライト／ダークモード自動追従、Per-Monitor DPI V2（高DPIくっきり表示）、ACアダプタ抜き差しの即時反映（`WM_POWERBROADCAST`）、1クリックでのレポートコピーに対応。
- **マルチランゲージ標準内蔵**: WindowsのUI言語を自動判定し、ヘッダーのボタンから **日本語 / English / 简体中文 / 繁體中文 / 한국어** を即座に切り替え可能。
- **安全・クリーン設計**: 管理者権限不要、ネットワーク通信なし、レジストリ書き込みなし。

## ショートカットキー・起動オプション

| 操作 | 内容 |
| :--- | :--- |
| `F5` | 今すぐ更新 |
| `Ctrl + C` | バッテリー情報レポートをクリップボードへコピー |
| `Esc` | アプリを終了 |

コマンドライン引数で起動言語を指定することもできます。

```powershell
BatteryInfo.exe --lang=ja     # 日本語
BatteryInfo.exe --lang=en     # English
BatteryInfo.exe --lang=zh-cn  # 简体中文
BatteryInfo.exe --lang=zh-tw  # 繁體中文
BatteryInfo.exe --lang=ko     # 한국어
```

## ビルド方法

### 必要な環境
- Windows 10 / 11 (x64)
- Visual Studio 2022（または Build Tools for Visual Studio）— **C++ によるデスクトップ開発** ワークロード

### クイックビルド（PowerShell）
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Config Release
```
成果物は `build\Release\BatteryInfo.exe` に出力されます。

### CMake でのビルド
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## コントリビュート・翻訳の追加

バグ報告・機能提案・新言語の翻訳追加を歓迎します。すべての翻訳文字列は [`src/i18n.cpp`](src/i18n.cpp) にまとまっており、単一EXEの軽量さを維持したまま簡単に言語を追加できます。詳しくは [CONTRIBUTING.md](CONTRIBUTING.md) をご覧ください。

## ライセンス

Copyright (c) 2026 yrkm  
[MIT License](LICENSE) のもとで公開されています。
