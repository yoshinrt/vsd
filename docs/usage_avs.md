---
layout: default
title: 'AviSynth+ での VSDFilter の使用方法'
permalink: /usage_avs.html
---

# AviSynth+ 版 VSDFilter のインストール

プラグイン dll は x86 版と x64 版があります．また '+' 版ではない AviSynth は非対応です．

x86 版は，zip 内の avisynth_x86 の中身を C:\Program Files (x86)\AviSynth+\plugins+\ にコピーしてください．  
x64 版は，zip 内の avisynth_x64 の中身を C:\Program Files (x86)\AviSynth+\plugins64+\ にコピーしてください．

コピー後のファイル配置イメージ:
```
C:\Program Files (x86)\AviSynth+\
   +- plugins+\
   |  +-- vsd_filter_avs.dll
   |  +-- vsd_plugins\
   +- plugins64+\
      +-- vsd_filter_avs.dll
      +-- vsd_plugins\
```

# AviSynth+ スクリプト (.avs) の作成

AviUtl にて[同期作業](usage.html)を行った後，cfgファイルの「保存」を行うことで，.avs を作成できます．

VSDFilter フィルタ関数の引数については，AviUtl での設定がそのまま反映されるため，そのまま使用できます．  
動画オープンの記述は環境依存のため，修正が必要です．標準では LSMASH Source プラグインで開く記述になっています．入力クリップは **YUY2 形式**である必要があります．それ以外の形式を渡すとエラーになります．

出力される .avs 例:
```
file="C:\Data\Video\FILE0001.mp4" # fps=30000.0/1001
AudioDub(LSMASHVideoSource(file, format="YUY2"), LSMASHAudioSource(file))
VSDFilter( \
    gps_file="C:\Data\Video\gps_log.nmea", \
    skin_file="standard_r.js", \
    video_start=41, \
    video_end=18023, \
    gps_start=4774, \
    gps_end=14374, \
    start_width=180, \
    mark="6867" \
)
```

# フィルタ関数 VSDFilter 詳細

`VSDFilter` は AviSynth+ の動画クリップに VSD のメーターや走行情報を重ねるフィルタです．

## ログ・スキンの引数

| 引数 | 型・既定値 | 意味 |
| --- | --- | --- |
| `log_file` | 文字列 `""` | 車両ログファイルのパス． |
| `log_file_reader` | 文字列 `""` | 車両ログを読む VSD ログリーダー関数名．指定した値はログリーダーに渡されます． |
| `gps_file` | 文字列 `""` | GPS ログファイルのパス． |
| `gps_file_reader` | 文字列 `""` | GPS ログを読む VSD ログリーダー関数名．指定した値はログリーダーに渡されます． |
| `lap_chart` | 文字列 `""` | ラップチャートファイルのパス．指定したファイルを読み込めない場合はエラーになります． |
| `skin_file` | 文字列 `""` | 使用するスキンファイル名またはパス．省略時は `standard_r.js` が使われます．スキンのパスは VSD プラグインのディレクトリを基準に解決されます． |

ログファイルが空文字列の場合，そのログは読み込まれません．`log_file_reader` と `gps_file_reader` はそれぞれ対応するログリーダーへ渡されます．空文字列を指定した場合のリーダー選択方法は，このフィルタの実装だけでは確定できません．

## 表示・同期設定

| 引数 | 型・既定値 | 意味 |
| --- | --- | --- |
| `video_start`, `video_end` | 整数 `0` | 動画側の同期範囲の開始・終了フレーム． |
| `log_start`, `log_end` | 整数 `0` | 車両ログ側の同期範囲の開始・終了時刻． |
| `gps_start`, `gps_end` | 整数 `0` | GPS ログ側の同期範囲の開始・終了時刻． |
| `map_length` | 整数 `240` | 走行軌跡を表示する時間の長さ (秒)．AviUtl の「走行軌跡長さ」に相当します． |
| `map_angle` | 整数 `0` | 走行軌跡の回転角度．単位は 0.1 度です (例: `900` は 90 度)． |
| `start_width` | 整数 `200` | GPS ログがある場合の自動ラップ計測に使うスタートラインの幅．メートル単位の幅に 10 を掛けた値です．`0` は手動計測，`-1` はジムカーナモードです． |
| `lap_time` | 整数 `1` | ラップタイム表示の有効・無効 (`1` / `0`)． |
| `graph` | 整数 `0` | グラフ表示の有効・無効 (`1` / `0`)． |
| `prefer_gps` | 整数 `0` | 車両ログと GPS ログの両方がある場合に GPS ログを優先するか (`1` / `0`)． |
| `saving` | 整数 `0` | `Vsd.IsSaving` としてスキンに渡す値 (`1` / `0`)．AviSynth+ の実際の保存状態を自動判定するのではなく，この引数の値が使われます． |

動画の `video_start`～`video_end` に対応するログ時刻は，`log_start`～`log_end` または `gps_start`～`gps_end` の間を線形に対応付けます．ログ側の時刻引数はフレーム番号ではなく，内部時刻値です (1 ミリ秒あたり 16 単位)．通常は AviUtl が出力した設定値を引き継いで使用します．

`map_length` の設定範囲 0～1000，`map_angle` の設定範囲 0～3600，`start_width` の設定範囲 -1～1000 は AviUtl の設定 UI における範囲です．AviSynth+ 側の `VSDFilter` 関数は整数を受け取りますが，これらの範囲を検証・制限しません．

`map_length = 0` の場合は走行軌跡を表示しません．ログの地理的な範囲が縦横とも 10 km 以内の場合，それ以外の値は現在位置の前後に表示する秒数として使われます．範囲が 10 km を超えるログでは，全軌跡を表示します．

## ラップ・マークの引数

| 引数 | 型・既定値 | 意味 |
| --- | --- | --- |
| `mark` | 文字列 `""` | 手動ラップ計測に使う動画フレーム番号をカンマ区切りで指定します (例: `mark = "120, 950, 1770"`)． |
| `lap_chart_start`, `lap_chart_end` | 整数 `0` | ラップチャートのカメラ車両のラップタイムを動画上に割り当てる開始・終了フレームです． |
| `lap_start` | 整数 `0` | 自動ラップデータを作成する際の開始範囲値です． |
| `lap_end` | 整数 `INT_MAX` | 自動ラップデータを作成する際の終了範囲値です． |
