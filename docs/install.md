---
layout: default
title: 'インストール・初期設定手順'
permalink: /install.html
---

※すでに AviUtl を使っている等，インストーラに頼らずに手動でインストールする場合は[こちら](manual_install.html)．<br>

1. [ダウンロード](index.html#ダウンロード)から vsd_filter_gps???.exe をダウンロードし，実行してください．すると自動的に AviUtl, VSD for GPS, L-SMASH Works, ffdshow のダウンロード・インストールを行います．

2. インストールが完了したら，AviUtl メニューの ファイル→環境設定→システムの設定 で「システムの設定」タイアログを開きます．そこの「再生ウィンドウの動画再生をメインウィンドウに表示する」にチェックを入れます．そして OK を押したあと，**AviUtl を一旦終了します．**<br>
   [![](replay_setting.png?height=208&width=320)](replay_setting.png)
3. エンジン回転数が取得できるログをリードする場合のみ：正しいギアポジションを表示するためにギアレシオの設定を行います．<br>
   (AviUtl インストールフォルダ)\vsd_plugins\_user_config.js をテキストエディタで開きます．
   ```
   // ギア比の設定  各ギアの エンジン回転[rpm]／スピード[km/h] を設定
   GEAR_RATIO = [
    101.9192993,    // 1速
    61.08177186,    // 2速
    45.72406922,    // 3速
    35.95098573,    // 4速
    29.66828919,    // 5速  6速以降がある場合は同じように追加
   ];
   REV_LIMIT = 6500;    // レブリミット (上限)
   ```
   ここの，「GEAR_RATIO」の各数値をご自分の車に合わせて修正します．各ギアにおける 「エンジン回転数」／「時速」の数値を GEAR_RATIO に設定します．例えば 1速で 60km/h 時に 6000rpm ならば，「6000/60,」と記述します．GEAR_RATIO の要素数は車のギア数に応じて増減してください．<br>
   また「REV_LIMIT」にレブリミット値を設定します．スキンによっては，レブリミットを超えた場合に点滅する等の効果が現れます．
### google_maps.js，streetview.js を使用する場合

google_maps.js，streetview.js を使用する場合：Google サーバにアクセスし地図・画像データを得るために，「API キー」が必要です．<br>
   キーは無料で取得出来ます．キー取得方法は以下を参照してください．<br>
   - Google マップの場合：[こちら](https://developers.google.com/maps/documentation/staticmaps/?hl=ja#api_key)
   - ストリートビューの場合：[こちら](https://developers.google.com/maps/documentation/streetview/index?hl=ja#api_key)
   キーの文字列自体は，Google マップとストリートビュー共通で 1つあれば十分です．<br>
   キーを取得したら，vsd_plugins\_user_config.js をテキストエディタで開きます．"～" の部分を取得したキーに書き換えてください．
   ```
   GoogleAPIKey = [
     "AIzaSyABCDEFGHIJKLMNOPQRSTUVWXYZabcdefg", // 例
   ];
   ```
