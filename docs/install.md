---
layout: default
title: 'インストール・初期設定手順'
permalink: /install.html
---

# 基本的なインストール

1. [AviUtl のお部屋](http://spring-fragrance.mints.ne.jp/aviutl/)から，aviutl???.zip をダウンロードし，適当な解凍ソフトで解凍します．
1. [ダウンロード](index.html#ダウンロード)から vsd_filter_r???.zip をダウンロードし，解凍してください．そして avi_utl\vsd_filter_gps.auf と aviutl\vsd_plugins フォルダを AviUtl.exe と同じ場所にコピーしてください．\
   [![](install.png?height=190&width=320)](install.png)

---

# ほぼ必須：ffdshow のインストール

1. [こちら](https://sourceforge.net/projects/ffdshow-tryout/files/SVN%20builds%20by%20clsid/generic%20builds%20(old)/)から ffdshow_rev3631_20101115_clsid.exe をダウンロードし，インストーラを実行します．最後まで「次へ」を押していけば OK です．\
    ★重要★ ffdshow の rev3631 **以前**のバージョンでないと，あとで説明する圧縮 Codec が選択できません．上記のリンク以外から ffdshow を入手する場合は注意してください．

---

# *.mp4 を読み込む場合：L-SMASH Works のインストール

1. [こちら](https://pop.4-bit.jp/?page_id=7929)から L-SMASH Works の最新版をダウンロードし，解凍してください．そして lwinput.aui を AviUtl.exe と同じ場所にコピーしてください．

---

# MPEG-2 を読み込む場合：m2v.vfp のインストール

1. [こちら](http://www.marumo.ne.jp/mpeg2/)から m2v_vfp-???.lzh をダウンロードし，解凍してください．そして m2vconf.exe と m2v.vfp を AviUtl.exe と同じ場所にコピーしてください．
1. コピーした m2vconf.exe を実行します．そのまま何もせず「決定」を押します．
1. AviUtl.exe と同じ場所にコピーした m2v.vfp を m2v.aui にリネームします．

---

# インストール後の基本設定

1. [ダウンロード](index.html#ダウンロード)から vsd_filter_gps???.exe をダウンロードし，実行してください．すると自動的に AviUtl, VSD for GPS, L-SMASH Works, ffdshow のダウンロード・インストールを行います．
1. インストールが完了したら，AviUtl メニューの ファイル→環境設定→システムの設定 で「システムの設定」タイアログを開きます．そこの「再生ウィンドウの動画再生をメインウィンドウに表示する」にチェックを入れます．そして OK を押したあと，**AviUtl を一旦終了します．**\
   [![](replay_setting.png?height=208&width=320)](replay_setting.png)
1. エンジン回転数が取得できるログをリードする場合のみ：正しいギアポジションを表示するためにギアレシオの設定を行います．\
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
   ここの，「GEAR_RATIO」の各数値をご自分の車に合わせて修正します．各ギアにおける 「エンジン回転数」／「時速」の数値を GEAR_RATIO に設定します．例えば 1速で 60km/h 時に 6000rpm ならば，「6000/60,」と記述します．GEAR_RATIO の要素数は車のギア数に応じて増減してください．\
   また「REV_LIMIT」にレブリミット値を設定します．スキンによっては，レブリミットを超えた場合に点滅する等の効果が現れます．

### Google API キー設定

google_maps.js，streetview.js を使って Google サーバから地図や画像を取得するには，API キーが必要です．\
   キーは無料で取得出来ます．キー取得方法は以下を参照してください．\
   - Google マップの場合：[こちら](https://developers.google.com/maps/documentation/staticmaps/?hl=ja#api_key)
   - ストリートビューの場合：[こちら](https://developers.google.com/maps/documentation/streetview/index?hl=ja#api_key)
   キーの文字列自体は，Google マップとストリートビュー共通で 1つあれば十分です．\
   キーを取得したら，vsd_plugins\_user_config.js をテキストエディタで開きます．"～" の部分を取得したキーに書き換えてください．
   ```
   GoogleAPIKey = [
     "AIzaSyABCDEFGHIJKLMNOPQRSTUVWXYZabcdefg", // 例
   ];
   ```
