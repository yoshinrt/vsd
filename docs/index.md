---
layout: default
title: 'VSD for GPS'
permalink: /index.html
---

---

# 目次

1. [ダウンロード](#ダウンロード)
1. [概要](#概要)
1. [インストール・初期設定手順](install.html)
1. [使用方法 (AviUtl)](usage.html)
1. [使用方法 (AviSynth+)](usage_avs.html)
1. [画面表示説明](screen_explanation.html)
1. [簡易ラップタイム計測](laptime.html)
1. スキンファイル別の解説
  - [レースモニター機能 (race_monitor.js)](race_monitor.html)
  - [ストリートビュー合成 (streetview.js)](streetview.html)
1. [スキンファイルの作成](skin.html)
1. [ログファイルリーダ プラグインの作成](log_reader.html)
1. [Q&A](q_and_a.html#qa)

---

# 概要

## 機能概要

<iframe title="YouTube video player" class="youtube-player" type="text/html" src="https://www.youtube.com/embed/VmpCkBfSSo8?rel=0&wmode=opaque" frameborder="0" allowfullscreen="true" width="560" height="315"></iframe>

VSD for GPS (以下，VSD) は，GPS データロガーで記録したログファイルと，車載ビデオカメラの映像を合成してメーターを合成表示 (スーパーインポーズ) するソフトです．主に以下のような機能があります．

- スピードメーター・加速度の合成表示
- タコメータ・ギアポジション・アクセル開度の合成表示 (※ログにデータが有る場合のみ)
- 地図 (OpenStreetMap, Google マップ) の合成表示
- 走行ラインの表示
- 簡易ラップタイム計測・表示
- [Google ストリートビュー上で GPS ログを再生](streetview.html)
- レース動画に全車ラップタイム，全車走行位置表示を行う[レースモニター機能](race_monitor.html)
- これらの表示・画面デザインをユーザが自由に作成可能なスキン機能

読み込み可能なログファイル形式は，以下のとおりです．

- NMEA-0183 フォーマット
- *.gpx フォーマット
- KML (Google マイマップ，Android の My tracks)
- [LAP+ / Lap+Android](http://dp3.jp/) 用ログファイル *.dp3 *.dp3x 形式
- Android アプリの [Torque Lite](https://play.google.com/store/apps/details?id=org.prowl.torquefree&feature=search_result#?t=W251bGwsMSwyLDEsIm9yZy5wcm93bC50b3JxdWVmcmVlIl0.) ログ
- RaceChrono の *.rcz
- DriftBox / PerformanceBox の *.dbn

標準で読み込めるログは以上ですが，ログファイルリーダ プラグイン (JavaScript) を自作することで，事実上どんなログ形式でも読み込めます．

VSD は，フリーの動画編集ソフトとして有名な AviUtl のプラグインモジュールとして動作しますので，別途 AviUtl が必要です．

## 動作確認環境

- Windows11 (x64)
- AviUtl v1.00
- AviSynth+ 3.7.6 (x86/x64)
- Torque Lite 1.1.49
- GPS機器: PhotoMate887 (ログ記録周期: 5Hz・10Hz)

---

# ダウンロード

## ★ダウンロード前に必ずお読みください★

- スキンスクリプト開発者様向け：r777 からスキンスクリプト内でログデータを参照する方法が変更されました．これによるエラーを回避するために，[こちら](skin.html#スキンスクリプトの基本)を参考にスキンスクリプトに Include() を追加してください．
- メーター合成後に何も設定せずに動画を保存すると，動画ファイルサイズが巨大になり，時間もたいへんかかります．動画保存時は必ず圧縮コーデックの設定をしてください．詳細は「[メーター合成した動画を保存する](usage.html#メーター合成した動画を保存する)」を参照してください．

[ダウンロードはこちら](https://github.com/yoshinrt/vsd/releases)
