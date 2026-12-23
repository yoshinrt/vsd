---
layout: default
title: 'ストリートビュー (streetview.js)'
permalink: /streetview.html
---

# ストリートビュー (streetview.js)

<iframe title="YouTube video player" class="youtube-player" type="text/html" src="https://www.youtube.com/embed/Q7YH6T_X_Yc?rel=0&wmode=opaque" frameborder="0" allowfullscreen="true" width="480" height="360"></iframe>

streetview.js スキンは，Google ストリートビューの画像を使用して GPS ログを再生するスキンです．車載カメラがなくても，GPS ログだけで車載動画 (っぽい) 映像を作ることができます．また，[Google マイマップ](https://www.google.com/maps/d/)で作成したルート (KML) もリードできますので，この場合 GPS ログも必要ありません (Google マイマップの KML リード時は，速度は 60km/h に固定されます)．

ストリートビューの画像は (おそらく) 約 10m 間隔で撮影されているので，実時間で GPS ログを再生してもカクカクの動画になってしまいます．また，Google 側の制約により，ストリートビュー画像の取得は 25,000枚/日に制限されており，これは 30fps の動画で 14分ほどの動画しか作れません．したがって，上の動画のような hyperlapse (早送り) のような映像を作るのに適していると思われます．

AviUtl での再生時は，Google サーバから画像を取得する関係で，約 7.5fps でしか再生できません．動画を保存すると，保存した動画は 30fps の動画になります．

---

## 使用方法

1. このスキンは Google サーバにアクセスし画像データを得ています．Google サーバにアクセスするためには「API キー」が必要です．キーは無料で取得出来ます．キー取得方法は[こちら](install.html#google-api-キー設定)を参照してください．キーを取得したら，`_user_config.js` を直接書き換えて，API キーを設定します．
1. このスキンには車載動画は必要ありませんが，AviUtl には何らかの動画を読み込む必要があります．[こちら](https://github.com/yoshinrt/vsd/releases/download/release_r986/blank.zip)に 640x480pix，黒画面の avi ファイルを用意しましたので，ダウンロード・解凍後に，AviUtl に読み込んでください．
1. 「VSD メーター合成」ダイアログボックスで GPS ログを読み込みます．
1. [streetview.cfg](https://github.com/yoshinrt/vsd/releases/download/release_r986/streetview.cfg) をダウンロードして下さい．「VSD メーター合成」ダイアログボックスで cfg ファイルの「開く」ボタンを押し，ダウンロードした `streetview.cfg` を読み込みます．この cfg を読み込むことで 20倍速の動画を作成することができます．倍率を変更したい場合は，cfg ファイルを編集し `gps_end=???` に，倍率 * 1000 の値を指定してください．
1. AviUtl のメインスライダなどを使用して，GPS ログ最後のフレームを表示させます．その状態で `]` キーを押し，それ以降の動画をエンコード・保存しないようにします．
1. あとは AviUtl の機能を使用して，動画のエンコード・保存を行ってください．

### 倍速設定についてのヒント

上で説明されたとおり，GPS ログ再生倍率が低すぎると，連続した複数フレームが同じ画像になり，結果としてカクカクした動画になります．理想的な動画は，毎フレームが違う画像になり，なおかつフレーム間の距離が長すぎない (倍率が大きすぎない) 倍率であると言えます．最適な倍率は GPS ログの速度とストリートビューの画像の撮影間隔距離によって決まり，以下の式で求められます．

**最適倍率 = ストリートビュー撮影間隔[m] * 108 / 速度[km/h]**

Google マイマップで作成した KML リード時は時速は 60km/h 固定であり，またストリートビューの撮影間隔は 10m と思われるため，最適な倍率は 10 * 108 / 60 = 18倍 ということになります．

実走行 GPS ログの場合は，そのログで最も長い時間現れる時速に合わせて倍率を決定すると良いと思われます．
