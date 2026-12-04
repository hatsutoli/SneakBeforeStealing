Sneak Before Stealing SKSE 1.1.2
GOG 1.6.1179ロード拒否修正 / ESPなし / Papyrus不要 / MCM不要

■ 今回の更新
v1.1.1でGOG版のロードが拒否される不具合を修正しました。
同じDLLで1.5.97.0、1.6.1170.0、1.6.1179.0（GOG）、1.7.104.0に対応します。
SKSEが渡すGOG配信元識別子（末尾1）を対応宣言・Query・Loadで正しく扱います。
ゲームのバージョンは1.6.1179のままです。Address Libraryのファイル名も末尾0のまま使用してください。
盗み防止、警告表示、言語切替、設定保存、フック設置の処理は1.1.0を維持しています。

■ 導入・更新
MODマネージャーでZIPを導入し、旧版の同名DLLを置き換えてください。
既存の設定を維持するには、現在使用中のINIを残してDLLだけを更新してください。
同梱の初期INIで置き換えると、有効・日本語・MessageBoxへ戻ります。
旧版と新版のDLLを別名で複数配置しないでください。

MODルートはData相当です：
SKSE/Plugins/SneakBeforeStealing.dll
SKSE/Plugins/SneakBeforeStealing.ini

MO2のOverwriteに同名INIがある場合は、そのファイルが優先されることがあります。
設定変更後も表示が戻る場合は、MO2で実際に使用されるINIを確認してください。

■ 必須要件（別途導入）
・ゲームのランタイムに対応するSKSE64。
・ゲームのランタイムに対応するAddress Library for SKSE Plugins。
・対応するMicrosoft Visual C++ v14 Redistributable（x64）。最新版を推奨します。

GOG 1.6.1179では、GOG用SKSE64と、versionlib-1-6-1179-0.binを含むAddress Libraryを使用してください。
Steam 1.6.1170用のSKSEやアドレスファイルを名前だけ変えて流用しないでください。
SKSE Menu Frameworkはゲーム内設定画面に必要です。INI設定のみでも使用できます。
SKSE、Address Library、SMF、VC++ランタイムやゲームファイルは同梱していません。
上記4つ以外のランタイムとVRは対応対象外です。

■ 動作
機能が有効な場合、潜行していない状態での窃盗操作を止めます。
連打しても制限は解除されません。
潜行中は視認・発見状態を条件に制限せず、通常の取得処理を許可します。
目撃時の犯罪処理、賞金、盗品扱いは通常どおりです。
通常の所有者のいない物、自分の持ち物は制限対象外です。
標準コンテナの取得・すべて取るにも対応しています。
本を読むだけの操作、解錠自体は制限しない設計です。
独自QuickLootやスクリプトによる直接取得など、標準経路を通らない操作は別扱いになる場合があります。
Dynamic Stealing Blocking SKSEとの併用では、そちらの視認制限が残るため無効にしてください。

■ ゲーム内設定
SKSE Menu Framework → Sneak Before Stealing → Settings
順序：機能オン・オフ → 言語 → 警告の表示方法 → 動作説明 → 警告文プレビュー → 保存状態。

警告は次の3種類から選べます。
0：MessageBox（初期値）。OKボタン付きの警告です。
1：左上の通知。標準HUDの通知欄を使い、確認ボタンは出しません。
2：非表示。警告を出しませんが、盗み防止は引き続き有効です。

HUD通知は連打時でも1秒に1回までです。表示位置・見た目は使用中のHUDに従います。
警告文：盗むには、先に潜行状態になってください。
English：You must be sneaking before you can steal.
言語と警告表示は即時切替・自動保存します。
日本語表示には、ゲームUIとSMFそれぞれに日本語を表示できるフォントが必要です。

■ INI設定
ゲーム終了中にData/SKSE/Plugins/SneakBeforeStealing.iniを編集してください。
[General]
Enabled=1
Language=1
WarningMode=0

Enabled：1=盗み防止有効、0=無効。
Language：0=English、1=日本語。
WarningMode：0=MessageBox、1=HUD通知、2=非表示。
WarningModeがない旧INIや範囲外の値はMessageBoxとして扱います。
INI形式の変更はありません。1.0.0・1.1.0の設定をそのまま使用できます。
設定は全セーブ共通です。

■ ログ
通常はDocuments/My Games/Skyrim Special Edition/SKSE/SneakBeforeStealing.log。
GOGではDocuments/My Games/Skyrim Special Edition GOG/SKSE/SneakBeforeStealing.log。
実際のDocumentsフォルダの場所に従います。

■ ライセンス・参考
着想：RainyGayming / Dynamic Stealing Blocking SKSE。元MODのDLLや翻訳資産は含みません。
CommonLibSSE-NG、spdlog、fmt、DirectXTKのライセンスをlicensesフォルダに収録しています。
実装はalandtse/CommonLibSSE-NGとSKSE Menu Frameworkの公開APIを利用しています。

