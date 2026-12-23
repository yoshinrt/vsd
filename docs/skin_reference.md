---
layout: default
title: 'VSD スキンスクリプト用オブジェクト リファレンス'
permalink: /skin_reference.html
---

---

# <a id="TOC-VSD-"></a>VSD 組込みオブジェクト一覧

| オブジェクト名 | 説明 |
| --- | --- |
| [グローバルメソッド・オブジェクト](#Object_Global) | どのオブジェクトにも属さない，グローバルなメソッド・オブジェクトです |
| [Vsd](#Object_Vsd) | 画面描画等，VSD システムの基本となるオブジェクトです |
| [Log](#Object_Log) | 走行データの取得を行うためのオブジェクトです |
| [Image](#Object_Image) | 画像ファイルを扱うためのオブジェクトです |
| [Font](#Object_Font) | フォントを扱うためのオブジェクトです |
| [File](#Object_File) | ファイルを扱うためのオブジェクトです |

<a id="Object_Global"></a>

---

# <a id="TOC--"></a>グローバルメソッド・オブジェクト

## <a id="TOC--1"></a>一覧

| メソッド |  |
| --- | --- |
| [GetDistanceByLngLat( lng1, lat1, lng2, lat2 )](#Global_GetDistanceByLngLat) | 緯度・経度を指定した 2点間の距離を求めます |
| [Include( file )](#Global_Include) | 他の JavaScript ファイルをインクルードします |
| [MessageBox( string [, caption [, type]] )](#Global_MessageBox) | メッセージボックスを表示します |
| [Print( string )](#Global_Print) | コンソールに文字列表示します |
| [Printf( format [, arg ...] )](#Global_Printf) | 書式指定変換した文字列をコンソールに表示します |
| [Sprintf( format [, arg ...] )](#Global_Sprintf) | 書式指定変換した文字列を返します |

<a id="Global_MessageBox"></a>

---

## <a id="TOC--2"></a>メッセージボックスの表示

**MessageBox**( string [, caption [, type]] )<br>

### <a id="TOC--3"></a>パラメータ

- string<br>
  表示する文字列を指定します．
- caption<br>
  メッセージボックスのキャプションを指定します．省略時は，デフォルトのキャプションが表示されます．
- type<br>
  メッセージボックスのスタイルを指定します (解説参照)．省略時は MB_OK が指定されたものとみなされます．

### <a id="TOC--4"></a>返り値

成功すると，0 以外の値が返ります (解説参照)

### <a id="TOC--5"></a>解説

メッセージボックスを表示します．<br>

Windows API の MessageBox() と同等の機能です．type, 返り値についての詳細は[Windows API の解説ページ](https://msdn.microsoft.com/ja-jp/library/cc410914.aspx)を参照してください．Windows API の解説ページに記載の MB_*, ID* 定数は VSD でも使用できます．

<a id="Global_Print"></a>

---

## <a id="TOC--6"></a>コンソールへの文字列表示

**Print**( string )<br>

### <a id="TOC--7"></a>パラメータ

- string<br>
  表示する文字列を指定します．

### <a id="TOC--8"></a>返り値

返り値はありません．

### <a id="TOC--9"></a>解説

コンソールウィンドウを開き，そこにメッセージを表示します．<br>

MessageBox() は，そこで JavaScript の実行が一時停止してしまいますが，Print() は停止しませんので，JavaScript のデバッグ等で情報を表示したい場合などに便利です．

コンソールウィンドウを閉じるためには，コンソールウィンドウにフォーカスがある状態で Ctrl+C キーを押してください (ウィンドウ右上の閉じるボタンで閉じることはできません)．

<a id="Global_Printf"></a>

---

## <a id="TOC--10"></a>書式指定変換した文字列のコンソールへの表示

**Printf**( format [, arg ...] )<br>

### <a id="TOC--11"></a>パラメータ

- format<br>
  表示する文字列を指定します．
- arg<br>
  変換に使用する値を指定します．

### <a id="TOC--12"></a>返り値

返り値はありません．

### <a id="TOC--13"></a>解説

format に指定された書式に従って変換を行った文字列をコンソールウィンドウに表示します．C 言語の printf() と同等の機能です．<br>

コンソールウィンドウについては [Print()](#Global_Print) を，書式変換については [Sprintf()](#Global_Sprintf) を参照してください．

<a id="Global_Sprintf"></a>

---

## <a id="TOC--14"></a>書式指定変換した文字列の取得

**Sprintf**( format [, arg ...] )<br>

### <a id="TOC--15"></a>パラメータ

- format<br>
  表示する文字列を指定します．
- arg<br>
  変換に使用する値を指定します．

### <a id="TOC--16"></a>返り値

変換結果の文字列を返します．

### <a id="TOC--17"></a>解説

format に指定された書式に従って変換を行った文字列を取得します．C 言語の sprintf() と同等の機能です．<br>

Sprintf() で使用できる書式構文は[こちら](https://msdn.microsoft.com/ja-jp/library/56e442dc.aspx)を参照してください．
ただし，以下の機能は使用できません．

- 文字幅指定，精度指定の *

- 型フィールド文字の n p S Z

- サイズ指定の h l ll w I I32 I64

<a id="Global_Include"></a>

---

## <a id="TOC-JavaScript-"></a>他の JavaScript ファイルのインクルード

**Include**( file )<br>

### <a id="TOC--18"></a>パラメータ

- file<br>
        読み込む JavaScript ファイルを指定します

### <a id="TOC--19"></a>返り値

返り値はありません．

### <a id="TOC--20"></a>解説

他の JavaScript ファイルをインクルードします．<br>

file を「Vsd.SkinDir + "file.js"」等とすることで，インクルード元 *.js と同じディレクトリにある file.js をインクルードすることができます．

<a id="Global_GetDistanceByLngLat"></a>

---

## <a id="TOC-2-"></a>緯度・経度を指定した 2点間の距離を求める

**GetDistanceByLngLat**( lng1, lat1, lng2, lat2 )<br>

### <a id="TOC--21"></a>パラメータ

- lng1, lng2<br>
  地点 1, 2 の経度を度単位で指定します．西経時はマイナスの値になります．
- lat1, lat2<br>
  地点 1, 2 の緯度を度単位で指定します．南緯時はマイナスの値になります．

### <a id="TOC--22"></a>返り値

2点間の距離をメートル単位で返します．

### <a id="TOC--23"></a>解説

ヒュベニの公式を使用して，2点間の距離をメートル単位で返します．

<a id="Object_Vsd"></a>

---

# <a id="TOC-Vsd-"></a>Vsd オブジェクト

## <a id="TOC--24"></a>一覧

| プロパティ |  |
| --- | --- |
| [BestLapTime](#Vsd_BestLapTime) | ベストラップタイム |
| [Config_graph](#Vsd_Config_graph) | VSD 設定ダイアログの グラフ表示 取得 |
| [Config_lap_time](#Vsd_Config_lap_time) | VSD 設定ダイアログの ラップタイム表示 取得 |
| [Config_map_length](#Vsd_Config_map_length) | VSD 設定ダイアログの 走行軌跡長さ 取得 |
| [DateTime](#Vsd_DateTime) | GPS 時刻の取得 |
| [DiffTime](#Vsd_DiffTime) | 最速ラップとの時間差 |
| [ElapsedTime](#Vsd_ElapsedTime) | ラップ経過時間 |
| [FrameCnt](#Vsd_FrameCnt) | 現在のフレーム番号 |
| [FramePerSecond](#Vsd_FramePerSecond) | 動画の FPS |
| [Height](#Vsd_Height) | 動画の縦サイズ |
| [IsSaving](#Vsd_IsSaving) | AVIUtl が動画保存中かどうか |
| [LapCnt](#Vsd_LapCnt) | 走行中ラップ数 |
| [LapTime](#Vsd_LapTime) | 走行中ラップタイム |
| [MaxFrameCnt](#Vsd_MaxFrameCnt) | 動画の総フレーム数 |
| [MaxLapCnt](#Vsd_MaxLapCnt) | 総ラップ数 |
| [Revision](#Vsd_Revision) | VSD for GPS リビジョン番号 |
| [SkinDir](#Vsd_SkinDir) | スキンファイルが置かれているディレクトリ名 |
| [Width](#Vsd_Width) | 動画の横サイズ |
| メソッド |  |
| [DrawArc( x, y, a, b, start_angle, end_angle, color [, flag] )](#Image_DrawArc) | 円弧・楕円を描画します |
| [DrawCircle( x, y, r, color [, flag] )](#Image_DrawCircle) | 円・楕円を描画します |
| [DrawGSnake( x, y, r, ball_r, width, color_ball, color_line [, length] )](#Vsd_DrawGSnake) | G スネークを描画します |
| [DrawGoogleMaps( param )](#Vsd_DrawGoogleMaps) | Google マップを描画します サポート外 |
| [DrawGraph( x1, y1, x2, y2, font, flag, param )](#Vsd_DrawGraph) | 各種グラフを描画します |
| [DrawLapTime( x, y, align, font [, color [, color_best [, color_plus [, color_outline]]]] )](#Vsd_DrawLapTime) | ラップタイム表示を描画します |
| [DrawLapTimeLog( x, y, align, lap_num, font [, color [, color_best [, color_outline]]] )](#Vsd_DrawLapTimeLog) | ラップタイム表示を描画します |
| [DrawLine( x1, y1, x2, y2, color [, width [, pattern]] )](#Image_DrawLine) | 直線を描画します |
| [DrawLinearMeterScale( param )](#Vsd_DrawLinearMeterScale) | 線形メーター用の目盛りを描画します |
| [DrawMap( x1, y1, x2, y2, align, width, r, color_indicator, color_0g, color_plus, color_minus )](#Vsd_DrawMap) | 走行軌跡を描画します |
| [DrawMapPosition( x1, y1, x2, y2, align, width, color_line, font [, color_font [, color_outline]] )](#Vsd_DrawMapPosition) | 走行軌跡と全車位置を描画します |
| [DrawNeedle( x, y, r1, r2, min_angle, max_angle, value, color [, width] )](#Image_DrawNeedle) | 円形メータ用の針を描画します |
| [DrawRect( x1, y1, x2, y2, color [, flag] )](#Image_DrawRect) | 四角形を描画します |
| [DrawRoadMap( param )](#Vsd_DrawRoadMap) | 地図 (OpenStreetMap) を描画します |
| [DrawPolygon( points, color [, flag] )](#Image_DrawPolygon) | 多角形を描画します |
| [DrawRaceLapTime( x, y, align, num, font [, color [, color_outline]] )](#Vsd_DrawRaceLapTime) | 全車ラップタイムを表示します |
| [DrawRoundMeterScale( param )](#Vsd_DrawRoundMeterScale) | 円形メーター用の目盛りを描画します |
| [DrawText( x, y, text, font [, color [, outline_color]] )](#Image_DrawText) | 文字列を描画します |
| [DrawTextAlign( x, y, align, text, font [, color [, outline_color]] )](#Image_DrawText) | 文字列の配置方法を指定して文字列を描画します |
| [FormatTime( time )](#Vsd_FormatTime) | 数値を時間を表す文字列に変換します |
| [Geocoding](#Vsd_Geocoding) | Google マップの逆ジオコーディングによる住所を取得します |
| [PutImage( x, y, image [, align [, img_x , img_y , img_w , img_h ]] )](#Image_PutImage) | 画像を描画します |
| [PutPixel( x, y, color )](#Image_PutPixel) | 点を描画します |

---

## <a id="TOC--25"></a>動画の情報取得

<a id="Vsd_Width"></a>**Vsd.Width**<br>

動画の横サイズを取得します．<br>

<a id="Vsd_Height"></a>**Vsd.Height**<br>

動画の縦サイズを取得します．<br>

<a id="Vsd_FrameCnt"></a>**Vsd.FrameCnt**<br>

現在のフレーム番号を取得します．フレーム番号は 0 から始まります．<br>

<a id="Vsd_MaxFrameCnt"></a>**Vsd.MaxFrameCnt**<br>

動画の総フレーム数を取得します．<br>

<a id="Vsd_FramePerSecond"></a>**Vsd.FramePerSecond**<br>

動画の FPS を取得します．<br>

## <a id="TOC--26"></a>ラップ情報の取得

時間に関しては，すべてミリ秒単位の整数が取得されます．[FormatTime()](#Vsd_FormatTime) を使用することで，時間を表す文字列に変換できます．

<a id="Vsd_LapTime"></a>**Vsd.LapTime**<br>

現在走行中のラップタイムをミリ秒単位で取得します．現在がラップタイム計測中の期間でない場合は，TIME_NONE が返されます．<br>

<a id="Vsd_BestLapTime"></a>**Vsd.BestLapTime**<br>

ベストラップタイムをミリ秒単位で取得します．ラップタイム計測をおこなっていない場合は，TIME_NONE が返されます．<br>

<a id="Vsd_ElapsedTime"></a>**Vsd.ElapsedTime**<br>

現在走行中のラップの経過時間をミリ秒単位で取得します．現在がラップタイム計測中の期間でない場合は，TIME_NONE が返されます．<br>

<a id="Vsd_DiffTime"></a>**Vsd.DiffTime**<br>

現在走行中のラップの，ベストラップとの時間差をミリ秒単位で取得します．現在がラップタイム計測中の期間でない場合は，TIME_NONE が返されます．<br>

<a id="Vsd_DateTime"></a>**Vsd.DateTime**<br>

GPS 時刻を取得します．1970年1月1日0時0分0秒（UTC）からの経過時間（ミリ秒単位）です．<br>

<a id="Vsd_LapCnt"></a>**Vsd.LapCnt**<br>

現在走行中のラップ数を取得します．<br>

<a id="Vsd_MaxLapCnt"></a>**Vsd.MaxLapCnt**<br>

総ラップ数を取得します．<br>

## <a id="TOC-VSD-1"></a>VSD システム情報の取得

<a id="Vsd_Config_graph"></a>**Vsd.Config_graph**<br>

VSD 設定ダイアログの グラフ表示 のチェックボックス状態を取得します．<br>

<a id="Vsd_Config_lap_time"></a>**Vsd.Config_lap_time**<br>

VSD 設定ダイアログの ラップタイム表示 のチェックボックス状態を取得します．<br>

<a id="Vsd_Config_map_length"></a>**Vsd.Config_map_length**<br>

VSD 設定ダイアログの 走行軌跡長さ のスライダ値を取得します．<br>

<a id="Vsd_SkinDir"></a>**Vsd.SkinDir**<br>

スキンファイル (*.js) のディレクトリ名を取得します．<br>

<a id="Vsd_Revision"></a>**Vsd.Revision**<br>

VSD for GPS のリビジョン番号を取得します．<br>

<a id="Vsd_IsSaving"></a>**Vsd.IsSaving**<br>

AVIUtl が動画保存を実行中の場合，0 以外の値になります．<br>

<a id="Vsd_DrawGSnake"></a>

---

## <a id="TOC-G-"></a>G スネークの描画

**Vsd.DrawGSnake**( x, y, r, ball_r, width, color_ball, color_line [, length] )

### <a id="TOC--54"></a>パラメータ

- x, y<br>
  G メーターの中心座標を指定します．
- r<br>
  1G 時の半径を指定します．
- ball_r<br>
  G ボールの半径を指定します．
- width<br>
  G スネークの線の太さを指定します．
- color_ball<br>
  G ボールの[カラーコード](#Param_ColorCode)を指定します．
- color_line<br>
  G スネークの[カラーコード](#Param_ColorCode)を指定します．
- length<br>
  G スネークの長さを秒数で指定します．省略時は 3秒が指定されたものとみなされます．

### <a id="TOC--55"></a>返り値

返り値はありません．

### <a id="TOC--56"></a>解説

G メーター用に，下図のような G ボール (現在の加速度を示す円) と G スネーク (過去の G ボールの動きをトレースした線) を描画します．G スネークの時間的な長さは，length パラメータで設定します．<br>

r は，1G 時の半径であり，G メーター自体の半径ではないことに注意してください．例えば半径 100，最大値 1.5G の G メーターを描画する場合，r は 100 / 1.5 を設定することになります．

[![](DrawGSnake.png)](DrawGSnake.png)

<a id="Vsd_DrawGraph"></a>

---

## <a id="TOC--57"></a>グラフの描画

**Vsd.DrawGraph**( x1, y1, x2, y2, font, flag, param )

### <a id="TOC--58"></a>パラメータ

- x1, y1, x2, y2<br>
  グラフを表示する矩形範囲を指定します．
- font<br>
  グラフ数値を表示する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．
- flag<br>
  表示するグラフの表示方法保を指定します．<br>
  | GRAPH_HTILE | ：複数のグラフが選択され，またこのパラメータが指定されている場合，各グラフを横に並べて表示します． |
  | --- | --- |
  | GRAPH_VTILE | ：複数のグラフが選択され，またこのパラメータが指定されている場合，各グラフを縦に並べて表示します． |
  GRAPH_HTILE と GRAPH_VTILE はどちらも指定しないときは 0 を指定します．その場合はすべてのグラフが重ねて表示されます．
- param<br>
  表示するグラフ項目の指定，色等を指定する配列を指定します．詳細は解説を参照してください．

### <a id="TOC--59"></a>返り値

返り値はありません．

### <a id="TOC--60"></a>解説

スピード・加速度等のグラフを描画します．<br>

まず，MakeGraphParam() 呼び出し前に，描画したいグラフについてのパラメータを配列に指定します．以下に例を示します．

```
GraphParam = [
//  グラフ項目  数値フォーマット 色
    "Speed",    "%.0f km/h",    0x00FFFF,
    "Tacho",    "%.0f rpm",     0xFF4000,
    "Accel",    "%.0f %%",      0x00FF00,
    "Gx",       "%.2f G[lon]",  0x00FF00,
    "Gy",       "%.2f G[lat]",  0xFF00FF,
];
```

ひとつのグラフに付き，3つのパラメータを指定します．<br>

1つ目は，描画するグラフの項目です．Speed や Gx などといった，「[走行ログ情報の取得](#Log_Property)」で示されているパラメータ名を指定できる他，ログファイルリーダプラグインでオリジナルの項目を追加している場合，それも指定できます．また，実際にログに記録されていない項目名を指定することもでき，この場合単に無視されます．<br>

2つ目は，グラフの現在値を表示する数値フォーマットを指定します．「%.2f」等が現在の数値に置き換わり，例えば「%.2f」ならば小数点以下 2桁まで表示され，「%.0f」なら小数点以下は表示されません．また，「%」文字自体を表示したい場合は，「%%」と記述する必要があります．<br>

3つ目は，グラフを表示する[カラーコード](#Param_ColorCode)を指定します．

このように作成した配列を [DrawGraph()](#Vsd_DrawGraph) に指定してください．

<a id="Vsd_DrawLapTime"></a>

---

## <a id="TOC--61"></a>ラップタイム情報の描画

**Vsd.DrawLapTime**( x, y, align, font [, color [, color_best [, color_plus [, color_outline]]]] )

### <a id="TOC--62"></a>パラメータ

- x, y<br>
  ラップタイム情報を描画する座標を指定します．
- align<br>
  指定した座標に対し，ラップタイム情報をどのように配置するか ([アライメント](#Param_Align)) を指定します．
- font<br>
  ラップタイム情報を描画する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．
- color<br>
  文字列の[カラーコード](#Param_ColorCode)を指定します．省略時は，0xFFFFFF (白) が指定されたものとみなされます．
- color_best<br>
  ベストラップ，及び最速ラップとの時間差がマイナスの時に使用される[カラーコード](#Param_ColorCode)を指定します．省略時は，0x00FFFF (シアン) が指定されたものとみなされます．
- color_plus<br>
  最速ラップとの時間差がプラスの時に使用される[カラーコード](#Param_ColorCode)を指定します．省略時は，0xFF0000 (赤) が指定されたものとみなされます．
- color_outline<br>
  font が縁取り (FONT_OUTLINE) 属性付きで作成された[フォント](#Object_Font)の場合，縁取り部分の[カラーコード](#Param_ColorCode)を指定します．省略時は 0x000000 (黒) を指定したものとみなされます．font が縁取りでない場合，このパラメータは無視されます．

### <a id="TOC--63"></a>返り値

返り値はありません．

### <a id="TOC--64"></a>解説

下図のような，ラップタイムに関する情報を一括で表示します．<br>

上から，現在ラップの経過時間・ベストラップとの時間差・ベストラップ・過去 3ラップ分のタイムが表示されます．<br>

「ベストラップとの時間差」は，現在ラップとベストラップのタイム差がリアルタイムで表示されます．タイム差は走行距離から算出しているので，走行ラインが大幅に違っていたりすると不正確な値になります．<br>

「過去 3ラップ分のタイム」は，一番下に現在走行中のタイムが表示されます．一般的なレース放送やゲームなどと違い，現在ラップがゴールする前にそのタイムが表示されています．またベストラップは color_best で指定した色で表示されます．

[フォント](#Object_Font)によっては，表示が縦に綺麗に揃わない場合があります．この場合は，font 作成時に attr パラメータに FONT_FIXED を指定してください．

[![](DrawLapTime.png?height=200&width=192)](DrawLapTime.png)

<a id="Vsd_DrawRaceLapTime"></a>

---

## <a id="TOC--65"></a>全車ラップタイム情報の描画

**Vsd.DrawRaceLapTime**( x, y, align, num, font [, color [, color_outline]] )

### <a id="TOC--66"></a>パラメータ

- x, y<br>
  ラップタイム情報を描画する座標を指定します．
- align<br>
  指定した座標に対し，ラップタイム情報をどのように配置するか ([アライメント](#Param_Align)) を指定します．
- num<br>
  ラップタイムを表示する行数を指定します．<br>
  num > 0 時は，上位 num 人分のラップタイムが表示されます．全ドライバー人数が num に満たない場合でも，num 人分の表示スペースを使って表示します．<br>
  num = 0 時は，全ドライバーのラップタイムが表示されます．<br>
  num < 0 時は，上位 (-num) 人分のラップタイムが表示されます．全ドライバー人数が (-num) に満たない場合は，その人数分の表示スペースを使って表示します．<br>
  表示スペースの違いは，align に ALIGN_VCENTER または ALIGN_BOTTOM を指定時に，表示に差異が現れます．
- font<br>
  ラップタイム情報を描画する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．
- color<br>
  文字列の[カラーコード](#Param_ColorCode)を指定します．省略時は，0xFFFFFF (白) が指定されたものとみなされます．
- color_outline<br>
  font が縁取り (FONT_OUTLINE) 属性付きで作成された[フォント](#Object_Font)の場合，縁取り部分の[カラーコード](#Param_ColorCode)を指定します．省略時は 0x000000 (黒) を指定したものとみなされます．font が縁取りでない場合，このパラメータは無視されます．

### <a id="TOC--67"></a>返り値

返り値はありません．

### <a id="TOC--68"></a>解説

[レースモニター機能](race_monitor.html)における，全車ラップタイムを表示します．<br>

各車の順位・ドライバー名・周回数・ラップタイム・首位からの時間差を表示します．ラップタイムは，一般的なレース放送やゲームなどと違い，現在ラップがゴールする前にそのタイムが表示されています．

[フォント](#Object_Font)によっては，表示が縦に綺麗に揃わない場合があります．この場合は，font 作成時に attr パラメータに FONT_FIXED を指定してください．

<a id="Vsd_DrawLapTimeLog"></a>

---

## <a id="TOC--69"></a>ラップタイム履歴の描画

**Vsd.DrawLapTimeLog**( x, y, align, lap_num, font [, color [, color_best [, color_outline]]] )

### <a id="TOC--70"></a>パラメータ

- x, y<br>
  ラップタイム履歴を描画する座標を指定します．
- align<br>
  指定した座標に対し，ラップタイム履歴をどのように配置するか ([アライメント](#Param_Align)) を指定します．
- lap_num<br>
  タイムを表示する最大ラップ数を指定します．
- font<br>
  ラップタイム履歴を描画する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．
- color<br>
  文字列の[カラーコード](#Param_ColorCode)を指定します．省略時は，0xFFFFFF (白) が指定されたものとみなされます．
- color_best<br>
  ベストラップ，及び最速ラップとの時間差がマイナスの時に使用される[カラーコード](#Param_ColorCode)を指定します．省略時は，0x00FFFF (シアン) が指定されたものとみなされます．
- color_outline<br>
  font が縁取り (FONT_OUTLINE) 属性付きで作成された[フォント](#Object_Font)の場合，縁取り部分の[カラーコード](#Param_ColorCode)を指定します．省略時は 0x000000 (黒) を指定したものとみなされます．font が縁取りでない場合，このパラメータは無視されます．

### <a id="TOC--71"></a>返り値

返り値はありません．

### <a id="TOC--72"></a>解説

下図のような，ラップタイム履歴を表示します．<br>

一番下に現在走行中のタイムが表示されます．一般的なレース放送やゲームなどと違い，現在ラップがゴールする前にそのタイムが表示されています．またベストラップは color_best で指定した色で表示されます．<br>

[DrawLapTime()](#Vsd_DrawLapTime) とは違い，ラップタイムの一覧のみが表示されます．

[フォント](#Object_Font)によっては，表示が縦に綺麗に揃わない場合があります．この場合は，font 作成時に attr パラメータに FONT_FIXED を指定してください．

[![](DrawLapTimeLog.png?height=178&width=200)](DrawLapTimeLog.png)

<a id="Vsd_DrawMap"></a>

---

## <a id="TOC--73"></a>走行軌跡の描画

**Vsd.DrawMap**( x1, y1, x2, y2, align, width, r, color_indicator, color_0g, color_plus, color_minus )

### <a id="TOC--74"></a>パラメータ

- x1, y1, x2, y2<br>
  走行軌跡を表示する矩形範囲を指定します．
- align<br>
  上記で指定した矩形範囲内に走行軌跡をどのように配置するかを指定します．以下のパラメータの幾つかを `|' (OR 演算子) でつなげて指定します．
  | ALIGN_LEFT | ：矩形範囲の左端に配置します |
  | --- | --- |
  | ALIGN_HCENTER | ：矩形範囲の幅中央に配置します |
  | ALIGN_RIGHT | ：矩形範囲の右端に配置します |
  | ALIGN_TOP | ：矩形範囲の上端に配置します |
  | ALIGN_VCENTER | ：矩形範囲の高さ中央に配置します |
  | ALIGN_BOTTOM | ：矩形範囲の下端に配置します |
- width<br>
  走行軌跡の線の太さを指定します．
- r<br>
  自車位置を示す円の半径を指定します．
- color_indicator<br>
  自車位置を示す円の[カラーコード](#Param_ColorCode)を指定します．
- color_0g, color_plus, color_minus<br>
  それぞれ前後方向の G が 0 / 加速 / 減速時の走行軌跡の色を指定します．

### <a id="TOC--75"></a>返り値

返り値はありません．

### <a id="TOC--76"></a>解説

走行軌跡 (コースマップ) を表示します．走行軌跡は指定された矩形範囲内に収まる範囲の最大の大きさで描画されますので，横幅か高さのどちらかは範囲内いっぱいに描画されます．<br>

また，走行軌跡の時間的な長さは，VSD 設定ダイアログの「走行軌跡長さ」で設定された秒数の長さだけ描画されます．ただし簡易ラップタイム計測を行なっている場合は，走行中のラップの走行軌跡のみが表示されます．

<a id="Vsd_DrawMapPosition"></a>

---

## <a id="TOC--77"></a>走行軌跡と全車位置の描画

**Vsd.DrawMapPosition**( x1, y1, x2, y2, align, width, color_line, font [, color_font [, color_outline]] )

### <a id="TOC--78"></a>パラメータ

- x1, y1, x2, y2<br>
  走行軌跡を表示する矩形範囲を指定します．
- align<br>
  上記で指定した矩形範囲内に走行軌跡をどのように配置するかを指定します．以下のパラメータの幾つかを `|' (OR 演算子) でつなげて指定します．
  | ALIGN_LEFT | ：矩形範囲の左端に配置します |
  | --- | --- |
  | ALIGN_HCENTER | ：矩形範囲の幅中央に配置します |
  | ALIGN_RIGHT | ：矩形範囲の右端に配置します |
  | ALIGN_TOP | ：矩形範囲の上端に配置します |
  | ALIGN_VCENTER | ：矩形範囲の高さ中央に配置します |
  | ALIGN_BOTTOM | ：矩形範囲の下端に配置します |
- width<br>
  走行軌跡の線の太さを指定します．
- color_line<br>
  走行軌跡の色を指定します．
- font<br>
  ドライバー名を描画する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．
- color_font<br>
  ドライバー名の[カラーコード](#Param_ColorCode)を指定します．省略時は，0xFFFFFF (白) が指定されたものとみなされます．
- color_outline<br>
  font が縁取り (FONT_OUTLINE) 属性付きで作成された[フォント](#Object_Font)の場合，縁取り部分の[カラーコード](#Param_ColorCode)を指定します．省略時は 0x000000 (黒) を指定したものとみなされます．font が縁取りでない場合，このパラメータは無視されます．

### <a id="TOC--79"></a>返り値

返り値はありません．

### <a id="TOC--80"></a>解説

[レースモニター機能](race_monitor.html)において，走行軌跡 (コースマップ) と全車位置を表示します．走行軌跡は指定された矩形範囲内に収まる範囲の最大の大きさで描画されますので，横幅か高さのどちらかは範囲内いっぱいに描画されます．<br>

また，走行軌跡の時間的な長さは，VSD 設定ダイアログの「走行軌跡長さ」で設定された秒数の長さだけ描画されます．ただし簡易ラップタイム計測を行なっている場合は，走行中のラップの走行軌跡のみが表示されます．

<a id="Vsd_DrawGoogleMaps"></a>

---

## <a id="TOC-Google-"></a>Google マップの描画

**Vsd.DrawGoogleMaps**( param )

### <a id="TOC--81"></a>パラメータ

- param<br>
  Google マップ描画用のパラメータを格納したオブジェクトを指定します．オブジェクトの作成方法は[オブジェクトによるパラメータ一括指定](#Param_ObjParam)を参照してください．以下では，オブジェクトに必要なプロパティ名を説明します．
  - Zoom<br>
    ズームレベルを 0～21 で指定します
  - Maptype<br>
    地図タイプを**文字列で**指定します．
    | "roadmap" | ：地図 |
    | --- | --- |
    | "satellite" | ：航空写真 |
    | "terrain" | ：地形図 |
    | "hybrid" | ：地図+航空写真 |
  - X, Y<br>
    地図画像左上の x, y 座標を指定します．
  - Width<br>
    地図画像の幅を指定します．最大 640ピクセルまでです．
  - Height<br>
    地図画像の高さを指定します．最大 640ピクセルまでです．
  - IndicatorSize<br>
    自車インジケータ大きさ (半径) を指定します．
  - IndicatorColor<br>
    自車インジケータの[カラーコード](#Param_ColorCode)を指定します．
  - UpdateTime, UpdateDistance<br>
    地図の更新頻度を指定します．前回地図データを取得してから動画が UpdateTime ミリ秒以上経過し，かつ UpdateDistance ピクセル以上移動した場合にのみ，地図データを更新します．

### <a id="TOC--82"></a>解説

Google マップを描画します．

### <a id="TOC--83"></a>返り値

返り値はありません．

<a id="Vsd_DrawGoogleMaps_APIKey"></a>
このメソッドは Google にアクセスし地図データを得ています．Google マップにアクセスするためには「API キー」が必要です．キーは無料で取得できます．キー取得方法は[こちら](install.html#GoogleAPIKey)を参照してください．また，マップデータの取得は Google によって1日あたり 25,000 枚に制限されています．

類似機能である [DrawRoadMap()](#Vsd_DrawRoadMap) との機能比較は[こちら](#Vsd_GMaps_VS_OSM)を参照してください．

<a id="Vsd_DrawRoadMap"></a>

---

## <a id="TOC-OpenStreetMap-"></a>地図 (OpenStreetMap) の描画

**Vsd.DrawRoadMap**( param )

### <a id="TOC--84"></a>パラメータ

- param<br>
        地図描画用のパラメータを格納したオブジェクトを指定します．オブジェクトの作成方法は[オブジェクトによるパラメータ一括指定](#Param_ObjParam)を参照してください．以下では，オブジェクトに必要なプロパティ名を説明します．
  - Zoom<br>
    ズームレベルを 0～19 で指定します
  - Maptype<br>
    将来の拡張のために予約されています．<br>
    **必ず "openstreetmap" を指定してください．**
  - X, Y<br>
    地図画像左上の x, y 座標を指定します．
  - Width<br>
    地図画像の幅を指定します．
  - Height<br>
    地図画像の高さを指定します．
  - IndicatorSize<br>
    自車インジケータ大きさ (半径) を指定します．
  - IndicatorColor<br>
    自車インジケータの[カラーコード](#Param_ColorCode)を指定します．
  - PathColor<br>
    走行軌跡の[カラーコード](#Param_ColorCode)を指定します．-1 を指定すると走行軌跡を表示しません．
  - PathWidth<br>
    走行軌跡の線の幅を指定します．

### <a id="TOC--85"></a>返り値

返り値はありません．

### <a id="TOC--86"></a>解説

地図 (OpenStreetMap) を描画します．<br>

類似機能である [DrawGoogleMaps()](#Vsd_DrawGoogleMaps) と比べ，主に地図の著作権から来る制約が緩いものになっています．

<a id="Vsd_GMaps_VS_OSM"></a>
DrawRoadMap() と [DrawGoogleMaps()](#Vsd_DrawGoogleMaps) との機能比較を以下に示します．

|  | DrawGoogleMaps() | DrawLoadMap() |
| --- | --- | --- |
| 地図データ | Google マップ | OpenStreetMap |
| 地図種別 | ○道路地図，航空写真，地形図， 道路地図+航空写真 | ×道路地図 |
| 最大サイズ | ×640x640 | ○無制限 |
| 地図データ取得制限 | ×25,000枚 / 1日 | ○無制限 |
| API キーの取得 | ×必要 | ○不要 |
| 地図スクロール | ×設定したタイミングでスクロールし， それ以外では自車インジケータが移動 | ○自車インジケータは常に地図中央に固定， 地図がスムースにスクロールする |
| 走行軌跡表示 | ×なし | ○あり |

<a id="Vsd_Geocoding"></a>

---

## <a id="TOC-Google-1"></a>逆ジオコーディングによる住所取得

**Vsd.Geocoding**( param )

### <a id="TOC--87"></a>パラメータ

- param<br>
  逆ジオコーディング用のパラメータを格納したオブジェクトを指定します．オブジェクトの作成方法は[オブジェクトによるパラメータ一括指定](#Param_ObjParam)を参照してください．以下では，オブジェクトに必要なプロパティ名を説明します．
  - UpdateTime<br>
    住所の取得頻度を指定します．前回住所データを取得してから動画が UpdateTime ミリ秒以上経過した場合にのみ，住所データを更新します．

### <a id="TOC--88"></a>返り値

住所を表す文字列が返されます．

### <a id="TOC--89"></a>解説

逆ジオコーディングを実行し，住所を表す文字列を取得します．

結果は Vsd.Geocoding() の返り値として返されるほか，param.Address にも返されます．また，param.Result にはすべてのレスポンスが格納されます．逆ジオコーディングのレスポンスの詳細は[こちら](https://developers.google.com/maps/documentation/geocoding/?hl=ja#ReverseGeocoding)を参照してください．

Vsd.Geocoding() は何度実行されても，Google に対しては param.UpdateTime で指定した時間間隔でしかリクエストが実行されません．param.UpdateTime より短い間隔で実行された場合は，前回と同じ結果が返されます．また逆ジオコーディングのリクエストの実行は Google によって1日あたり 2,500 回に制限されています．

<a id="Vsd_DrawRoundMeterScale"></a>

---

## <a id="TOC--90"></a>円形メータ用目盛り描画

**Vsd.DrawRoundMeterScale**( param )

### <a id="TOC--91"></a>パラメータ

- param<br>
  描画用のパラメータを格納したオブジェクトを指定します．オブジェクトの作成方法は[オブジェクトによるパラメータ一括指定](#Param_ObjParam)を参照してください．以下では，オブジェクトに必要なプロパティ名を説明します．
  - X, Y<br>
    メーター円の中心座標を指定します．
  - R<br>
    メーター円の半径を指定します．
  - Line1Len, Line2Len<br>
    大目盛り・小目盛りの長さを指定します．
  - Line1Width, Line2Width<br>
    大目盛り・小目盛りの線の太さを指定します．
  - Line1Color, Line2Color<br>
    大目盛り・小目盛りの線の[カラーコード](#Param_ColorCode)を指定します．
  - Line1Cnt<br>
    MinAngle ～ MaxAngle の範囲を，大目盛りによって**最大**何分割するかを指定します．実際に何分割されるかは，解説を参照してください．
  - Line2Cnt<br>
    大目盛りを何分割して小目盛りを表示するかを指定します．
  - MinVal<br>
    メーターの最小数値を指定します．マイナス値も指定可能です．
  - MaxVal<br>
    メーターの最大数値を指定します．
  - MinAngle<br>
    メーター数値が最小の時の[角度](#Param_Angle)を指定します．
  - MaxAngle<br>
    メーター数値が最大の時の[角度](#Param_Angle)を指定します．MinAngle と値が等しい場合，360°の目盛りが描画されます．
  - NumR<br>
    数値を配置する円周の半径を指定します．
  - FontColor<br>
    目盛り数値を表示する[カラーコード](#Param_ColorCode)を指定します．
  - Font<br>
    目盛り数値を表示する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．

### <a id="TOC--92"></a>返り値

返り値はありません．

### <a id="TOC--93"></a>解説

円形メータ用の目盛り・数値を描画します．以下の 3 つのパーツから構成されます．

[![](DrawMeter.png?height=175&width=200)](DrawMeter.png)

- 目盛り数値

- 大目盛り．目盛り数値 1個につき一つの大目盛りが描画されます．

- 小目盛り．大目盛りを Line2Cnt 等分して描画されます．

何個の大目盛り (と目盛り数値) を描画するかは，MinVal, MaxVal と Line1Cnt から自動的に決定されます．つまり，MinVal ～ MaxVal の範囲が大目盛りによって最大で Line1Cnt 個に分割されるように，大目盛り 1つ分の値が調整されます．<br>

例えば，MinVal=0, MaxVal=120, Line1Cnt=12 の場合，0, 10, 20, ... , 120 と大目盛り (と数値) が描画され，大目盛りによって 12個に分割されます．<br>

ここで MaxVal=130 に変更すると，大目盛り間隔が 10 だと分割数が 13 個になってしまうため，大目盛り間隔は 20 に調整され 0, 20, 40, ... , 120 の数値が描画されます．

MaxAngle, MinAngle 値が等しい場合，360°の目盛りが描画され，また MaxVal に当たる数値は描画されません．例えば，MinAngle == MaxAngle, MinVal=0, MaxVal=10, Line1Cnt=10 とした場合，目盛り数値 10 は (0 に重なるため) 描画されません．

大目盛り・小目盛りは，それぞれ個別に長さ，太さ，色を指定できます．

目盛り数値は，幅・高さ中心点が半径 NumR の円周上になるように配置されます．

<a id="Vsd_DrawLinearMeterScale"></a>

---

## <a id="TOC--94"></a>線形メータ用目盛り描画

**Vsd.DrawLinearMeterScale**( param )

### <a id="TOC--95"></a>パラメータ

- param<br>
  描画用のパラメータを格納したオブジェクトを指定します．オブジェクトの作成方法は[オブジェクトによるパラメータ一括指定](#Param_ObjParam)を参照してください．以下では，オブジェクトに必要なプロパティ名を説明します．
  - Flag<br>
    メーターの描画方向，及び目盛り数値のアライメントを指定します．以下のパラメータの幾つかを `|' (OR 演算子) でつなげて指定します．
    | LMS_HORIZONTAL | ：水平のメータ用目盛りを描画します． |
    | --- | --- |
    | LMS_VERTICAL | ：垂直のメータ用目盛りを描画します． |
    | ALIGN_* | ：目盛り数値の文字列をどのように配置するか ([アライメント](#Param_Align)) を指定します． |
  - X, Y<br>
    メーターの座標を指定します．
  - Width<br>
    メーターの横幅 (LMS_HORIZONTAL 指定時)，縦高さ (LMS_VERTICAL 指定時) を指定します．マイナス値が指定された場合，通常の方向とは逆方向に目盛りが描画されます．
  - Line1Len, Line2Len<br>
    大目盛り・小目盛りの長さを指定します．マイナス値が指定された場合，通常の方向とは逆方向に目盛りが描画されます．
  - Line1Width, Line2Width<br>
    大目盛り・小目盛りの線の太さを指定します．
  - Line1Color, Line2Color<br>
    大目盛り・小目盛りの線の[カラーコード](#Param_ColorCode)を指定します．
  - Line1Cnt<br>
    MinVal ～ MaxVal の範囲を，大目盛りによって**最大**何分割するかを指定します．実際に何分割されるかは，解説を参照してください．
  - Line2Cnt<br>
    大目盛りを何分割して小目盛りを表示するかを指定します．
  - MinVal<br>
    メーターの最小数値を指定します．マイナス値も指定可能です．
  - MaxVal<br>
    メーターの最大数値を指定します．
  - NumPos<br>
    数値を配置する座標を，Y (LMS_HORIZONTAL 指定時)，X (LMS_VERTICAL 指定時) に対する相対位置で指定します．ここで指定された座標に対し，更に Flag で指定された[アライメント](#Param_Align)が加味され，最終的な目盛り数値描画位置が決まります．
  - FontColor<br>
    目盛り数値を表示する[カラーコード](#Param_ColorCode)を指定します．
  - Font<br>
    目盛り数値を表示する [Font](skin_reference.html#Object_Font) オブジェクトを指定します．

### <a id="TOC--96"></a>返り値

返り値はありません．

### <a id="TOC--97"></a>解説

線形メータ用の目盛り・数値を描画します．以下の 3 つのパーツから構成されます．

[![](DrawLinearMeterScale.png)](DrawLinearMeterScale.png)

- 目盛り数値

- 大目盛り．目盛り数値 1個につき一つの大目盛りが描画されます．

- 小目盛り．大目盛りを Line2Cnt 等分して描画されます．

何個の大目盛り (と目盛り数値) を描画するかは，MinVal, MaxVal と Line1Cnt から自動的に決定されます．つまり，MinVal ～ MaxVal の範囲が大目盛りによって最大で Line1Cnt 個に分割されるように，大目盛り 1つ分の値が調整されます．<br>

例えば，MinVal=0, MaxVal=120, Line1Cnt=12 の場合，0, 10, 20, ... , 120 と大目盛り (と数値) が描画され，大目盛りによって 12個に分割されます．<br>

ここで MaxVal=130 に変更すると，大目盛り間隔が 10 だと分割数が 13 個になってしまうため，大目盛り間隔は 20 に調整され 0, 20, 40, ... , 120 の数値が描画されます．

大目盛り・小目盛りは，それぞれ個別に長さ，太さ，色を指定できます．

<a id="Vsd_FormatTime"></a>

---

## <a id="TOC--106"></a>時間を表す文字列への変換

**Vsd.FormatTime**( time )

### <a id="TOC--107"></a>パラメータ

- time<br>
  ミリ秒単位の整数を指定します．

### <a id="TOC--108"></a>返り値

時間を表す文字列を返します．

### <a id="TOC--109"></a>解説

ミリ秒単位の数値を「1'23.456」などの時間を表す文字列に変換します．

<a id="Object_Log"></a>

---

# <a id="TOC-Log-"></a>Log オブジェクト

## <a id="TOC--110"></a>一覧

| プロパティ |  |
| --- | --- |
| [プロパティ名](#Log_Property) | (例: Speed) 現在の「プロパティ名」のログの値を取得します |
| [Min.プロパティ名](#Log_Property) | (例: Min.Speed)「プロパティ名」の最小値を取得します |
| [Max.プロパティ名](#Log_Property) | (例: Max.Speed)「プロパティ名」の最大値を取得します |
| メソッド |  |
| [ValueOfIndex( property, frame )](#Log_ValueOfIndex) | 任意の時刻のログの値を取得します |

<a id="Log_Property"></a>

---

## <a id="TOC--111"></a>走行ログ情報の取得

ログ情報のプロパティは，ログファイルリーダでどのプロパティを定義したかで使用できるかどうかが決まります．詳しくは[ログデータの VSD への渡し方](log_reader.html#Property)を参照してください．

例えば，Log.Speed は現在のスピードを取得します．また，Log.Min.Speed でスピードの最小値，Log.Max.Speed でスピードの最大値を取得します．<br>

以下では代表的なプロパティを示しますが，これらが常に使用できるとは限らず，また別のプロパティが使用できる事もあります．

all_property.js スキンを使用すると，そのときのログで参照できるプロパティをすべて表示できます．

<a id="Log_MaxSpeed"></a>**Log.Max.Speed**<br>

ログ中の最大スピードを取得します．<br>

<a id="Log_Speed"></a>**Log.Speed**<br>

現在のスピードを取得します．<br>

<a id="Log_Gx"></a>**Log.Gx**<br>

現在の左右方向の加速度を取得します．<br>

<a id="Log_Gy"></a>**Log.Gy**<br>

現在の前後方向の加速度を取得します．<br>

<a id="Log_MaxGx"></a>**Log.Max.Gx**<br>

左右方向の加速度の絶対値の最大値を取得します．<br>

<a id="Log_MaxGy"></a>**Log.Max.Gy**<br>

前後方向の加速度の絶対値の最大値を取得します．<br>

<a id="Log_ValueOfIndex"></a>

---

## <a id="TOC--112"></a>任意の時刻のログの値の取得

**Log.ValueOfIndex**( property, frame )<br>

### <a id="TOC--113"></a>パラメータ

- property<br>
        値を取得するプロパティ名を文字列で指定します．(例: "Speed")
- frame<br>
        値を取得する時刻を，フレーム番号で指定します．

### <a id="TOC--114"></a>返り値

取得したログの値を返します．property で指定されたプロパティが存在しない場合は，undefined が返ります．

### <a id="TOC--115"></a>解説

任意の時刻のログの値を取得します．<br>

Log.Speed などでは，現在値しか取得できませんが，ValueOfIndex() を使用することで，過去または未来の値を取得することができます．

時刻はフレーム番号で指定します．ミリ秒や，ログリーダのレコード番号ではありませんので注意してください．<br>

また frame には小数値を指定することができます．その場合は，例えば 10.3 を指定した場合，フレーム #10 と #11 の値から線形補間した値を取得します．

<a id="Object_Image"></a>

---

# <a id="TOC-Image-"></a>Image オブジェクト

## <a id="TOC--116"></a>一覧

| コンストラクタ |  |
| --- | --- |
| [Image( file )](#Image_Image) | 画像ファイルをロードします． |
| [Image( org_image )](#Image_Image2) | 既存の Image オブジェクトのコピーを作成します |
| [Image( w, h )](#Image_Image3) | 指定サイズの空の画像を作成します |
| プロパティ |  |
| [Width](#Image_Width) | 画像の横サイズ |
| [Height](#Image_Height) | 画像の縦サイズ |
| メソッド |  |
| [Dispose()](#Image_Dispose) | Image オブジェクトを明示的に破棄します |
| [Resize( width, height )](#Image_Resize) | 画像を拡大・縮小します |
| [Rotate( x, y, angle )](#Image_Rotate) | 画像を回転します |
| [PutPixel( x, y, color )](#Image_PutPixel) | 点を描画します |
| [DrawLine( x1, y1, x2, y2, color [, width [, pattern]] )](#Image_DrawLine) | 直線を描画します |
| [DrawRect( x1, y1, x2, y2, color [, flag] )](#Image_DrawRect) | 四角形を描画します |
| [DrawCircle( x, y, r, color [, flag] )](#Image_DrawCircle) | 円・楕円を描画します |
| [DrawArc( x, y, a, b, start_angle, end_angle, color [, flag] )](#Image_DrawArc) | 円弧・楕円を描画します |
| [DrawText( x, y, text, font [, color [, outline_color]] )](#Image_DrawText) | 文字列を描画します |
| [DrawTextAlign( x, y, align, text, font [, color [, outline_color]] )](#Image_DrawText) | 文字列の配置方法を指定して文字列を描画します |
| [PutImage( x, y, image [, align [, img_x , img_y , img_w , img_h ]] )](#Image_PutImage) | 画像を描画します |
| [DrawNeedle( x, y, r1, r2, min_angle, max_angle, value, color [, width] )](#Image_DrawNeedle) | 円形メータ用の針を描画します |
| [DrawPolygon( points, color [, flag] )](#Image_DrawPolygon) | 多角形を描画します |

<a id="Image_Image"></a>

---

## <a id="TOC--117"></a>コンストラクタ

image = new **Image**( file )<br>

### <a id="TOC--118"></a>パラメータ

- file<br>
        画像ファイル名を指定します．

### <a id="TOC--119"></a>解説

画像ファイルをオープンし，メモリに読込みます．読み込めるフォーマットは，BMP，GIF，JPEG，PNG，TIFF，Exif，WMF，EMF です．<br>

file を「Vsd.SkinDir + "file.png"」等とすることで，スキンファイルと同じディレクトリにある file.png をロードすることができます．

<a id="Image_Image2"></a>

## <a id="TOC-Image-1"></a>Image オブジェクトのコピー

image = new **Image**( org_image )<br>

### <a id="TOC--120"></a>パラメータ

- org_image<br>
        コピーしたい Image オブジェクトを指定します．

### <a id="TOC--121"></a>解説

Image オブジェクトをコピーします．同じ画像ファイルを複数読み込む場合，ファイルから読み込むより高速に処理できます．

<a id="Image_Image3"></a>

## 指定サイズの画像の作成

image = new **Image**( w, h )<br>

### パラメータ

- w<br>
  作成する画像の幅をピクセル単位で指定します．
- h<br>
  作成する画像の高さをピクセル単位で指定します．

### 解説

指定した幅と高さの Image オブジェクトを作成します．画像は透明な状態で初期化されます．

---

## <a id="TOC--122"></a>プロパティ

<a id="Image_Width"></a>
image.**Width**<br>

画像の幅を取得します．<br>

<a id="Image_Height"></a>
image.**Height**<br>

画像の高さを取得します．<br>

<a id="Image_Dispose"></a>

---

## <a id="TOC-Image-2"></a>Image オブジェクトの明示的な破棄

image.**Dispose**()<br>

### <a id="TOC--123"></a>パラメータ

パラメータはありません．

### <a id="TOC--124"></a>返り値

返り値はありません．

### <a id="TOC--125"></a>解説

Image オブジェクトを明示的に破棄します．<br>

JavaScript は，使用されなくなったオブジェクトは自動的に破棄されますが，メモリ節約のためにスクリプトで使用されなくなった時に，明示的に破棄することをおすすめします．

<a id="Image_Resize"></a>

---

## <a id="TOC--126"></a>画像サイズの変更

image.**Resize**( width, height )<br>

### <a id="TOC--127"></a>パラメータ

- width<br>
        変更後の画像幅を指定します．
- height<br>
        変更後の画像高さを指定します．

### <a id="TOC--128"></a>返り値

返り値はありません．

### <a id="TOC--129"></a>解説

画像を拡大・縮小して画像サイズを変更します．
<a id="Image_Rotate"></a>

---

## <a id="TOC--130"></a>画像の回転

image.**Rotate**( x, y, angle )<br>

### <a id="TOC--131"></a>パラメータ

- x, y<br>
        回転の中心となる x, y 座標を指定します．
- angle<br>
        回転する[角度](#Param_Angle)を度単位で指定します．

### <a id="TOC--132"></a>返り値

返り値はありません．

### <a id="TOC--133"></a>解説

画像を指定された座標を中心に回転します．<br>

画像サイズは変更されませんので，回転後の画像が画像範囲をはみ出る場合，はみ出た部分は切り捨てられます．また，画像範囲外の領域が画像範囲内に現れた場合，その領域は透明になります．

<a id="Image_PutPixel"></a>

---

## <a id="TOC-1-"></a>1ピクセルを描画

**image.PutPixel**( x, y, color )

### <a id="TOC--27"></a>パラメータ

- x, y<br>
  点を打つ座標を指定します．
- color<br>
  点の[カラーコード](#Param_ColorCode)を指定します．

### <a id="TOC--28"></a>返り値

返り値はありません．

### <a id="TOC--29"></a>解説

1ピクセルを，指定された座標に描画します．

<a id="Image_DrawLine"></a>

---

## <a id="TOC--30"></a>直線の描画

**image.DrawLine**( x1, y1, x2, y2, color [, width [, pattern]] )

### <a id="TOC--31"></a>パラメータ

- x1, y1<br>
  直線の開始座標を指定します．
- x2, y2<br>
  直線の終了座標を指定します．
- color<br>
  直線の色を[カラーコード](#Param_ColorCode)で指定します．
- width<br>
  直線の太さを指定します．省略時は 1 が指定されたものとみなされます．
- pattern<br>
  直線のパターンを指定します．省略時は 0xFFFFFFFF が指定されたものとみなされます．

### <a id="TOC--32"></a>返り値

返り値はありません．

### <a id="TOC--33"></a>解説

直線を描画します．

pattern で指定する数値により点線を描画することができます．pattern の各 bit が 1 のピクセルにのみ実際に描画される直線が，32ピクセルごとに繰り返されて，直線全体が描画されます．<br>

例えば 0xAAAAAAAA を指定すると 1ピクセルごとの点線，0xFFFF0000 なら 16ピクセル毎の点線が描画されます．

バグ: width に 1 以外を指定し，かつ [カラーコード](#Param_ColorCode)のアルファ値が 0x00 でも 0xFF でもない場合，アルファ値が正常に反映されません．

<a id="Image_DrawRect"></a>

---

## <a id="TOC--34"></a>四角形の描画

**image.DrawRect**( x1, y1, x2, y2, color [, flag] )

### <a id="TOC--35"></a>パラメータ

- x1, y1<br>
  長方形の頂点の座標を指定します．
- x2, y2<br>
  x1, y1 と対角をなす頂点の座標を指定します．
- color<br>
  長方形を描画する[カラーコード](#Param_ColorCode)を指定します．
- flag<br>
  長方形の内部を塗りつぶす場合，DRAW_FILL を指定します．

### <a id="TOC--36"></a>返り値

返り値はありません．

### <a id="TOC--37"></a>解説

長方形，またはその内部を塗りつぶした図形を描画します．

<a id="Image_DrawCircle"></a>

---

## <a id="TOC--38"></a>円の描画

**image.DrawCircle**( x, y, r, color [, flag] )

### <a id="TOC--39"></a>パラメータ

- x, y<br>
  円の中心座標を指定します．
- r<br>
  円の半径を指定します．
- color<br>
  円を描画する[カラーコード](#Param_ColorCode)を指定します．
- flag<br>
  円の内部を塗りつぶす場合，DRAW_FILL を指定します．

### <a id="TOC--40"></a>返り値

返り値はありません．

### <a id="TOC--41"></a>解説

円，またはその内部を塗りつぶした図形を描画します．

<a id="Image_DrawArc"></a>

---

## <a id="TOC--42"></a>円弧・楕円の描画

**image.DrawArc**( x, y, a, b, start_angle, end_angle, color [, flag] )<br>

**image.DrawArc**( x, y, a, b, c, d, start_angle, end_angle, color )

### <a id="TOC--43"></a>パラメータ

- x, y<br>
  円弧の中心座標を指定します．
- a, b<br>
  外側の楕円の x 方向 / y 方向の半径を指定します．
- c, d<br>
  内側の楕円の x 方向 / y 方向の半径を指定します．
- start_angle, end_angle<br>
  円弧の開始[角度](#Param_Angle)・終了[角度](#Param_Angle)を指定します．
- color<br>
  円弧の[カラーコード](#Param_ColorCode)を指定します．
- flag<br>
  楕円の内部を塗りつぶす場合，DRAW_FILL を指定します．start_angle と end_angle が等しくない場合，DRAW_FILL を指定することはできません．

### <a id="TOC--44"></a>返り値

返り値はありません．

### <a id="TOC--45"></a>解説

円弧または楕円を描画します．

[![](DrawArc.png?height=98&width=320)](DrawArc.png)

一つ目の書式では，太さ 1 の線で円弧・楕円を描画，または内部が塗りつぶされた楕円を描画します．<br>

二つ目の書式では，外側の円弧と内側の円弧で囲まれた，幅を持った円弧・楕円を描画します．<br>

start_angle と end_angle の値が等しい場合は，楕円が描画されます．
start_angle と end_angle の値が等しくない場合は，start_angle を開始[角度](#Param_Angle)として，時計回りに円弧が描画されます．したがって，start_angle と end_angle の指定順序には意味があります．

a と b が等しくない場合，start_angle, end_angle は実際に描画される角度とは異なります．イメージとしては，正円で指定の角度で円弧を描いた後，a, b にしたがって縦横比を変形させる感じです．

<a id="Image_DrawText"></a>

---

## <a id="TOC--46"></a>文字列の描画

**image.DrawTextAlign**( x, y, align, text, font [, color [, outline_color]] )<br>

**image.DrawText**( x, y, text, font [, color [, outline_color]] )

### <a id="TOC--47"></a>パラメータ

- x, y<br>
  文字列を描画する座標を指定します．
- align<br>
  指定した座標に対し，文字列をどのように配置するか ([アライメント](#Param_Align)) を指定します．
- text<br>
  表示する文字列を指定します．
- font<br>
  表示に使用する [Font](#Object_Font) オブジェクトを指定します．
- color<br>
  文字列の[カラーコード](#Param_ColorCode)を指定します．省略時は 0xFFFFFF (白) を指定したものとみなされます．
- outline_color<br>
  font が縁取り (FONT_OUTLINE) 属性付きで作成された[フォント](#Object_Font)の場合，縁取り部分の[カラーコード](#Param_ColorCode)を指定します．省略時は 0x000000 (黒) を指定したものとみなされます．font が縁取りでない場合，このパラメータは無視されます．

### <a id="TOC--48"></a>返り値

返り値はありません．

### <a id="TOC--49"></a>解説

文字列を描画します．<br>

image.DrawText は，image.DrawTextAlign の align パラメータに ALIGN_LEFT | ALIGN_TOP を指定したのと同じです．

<a id="Image_PutImage"></a>

---

## <a id="TOC--50"></a>画像の描画

**image.PutImage**( x, y, image [, align [, img_x , img_y , img_w , img_h ]] )

### <a id="TOC--51"></a>パラメータ

- x, y<br>
  画像を描画する座標を指定します．
- image<br>
  表示する [Image](#Object_Image) オブジェクトを指定します．
- align<br>
  指定した座標に対し，画像をどのように配置するか ([アライメント](#Param_Align)) を指定します．省略時は 0 を指定したものとみなされます．
- img_x, img_y, img_w, img_h<br>
  画像の一部だけを描画したい場合，画像内 x, y 座標，描画幅，描画高さを指定します．省略時は，画像全体が描画されます．

### <a id="TOC--52"></a>返り値

返り値はありません．

### <a id="TOC--53"></a>解説

指定された座標に対し指定された画像を描画します．

<a id="Image_DrawNeedle"></a>

---

## <a id="TOC--98"></a>円形メータ用針描画

**image.DrawNeedle**( x, y, r1, r2, min_angle, max_angle, value, color [, width] )

### <a id="TOC--99"></a>パラメータ

- x, y<br>
  針回転の中心座標を指定します．
- r1, r2<br>
  針の長さを指定します．詳細は解説を参照してください．
- min_angle<br>
  メーター数値が 0 の時の針の[角度](#Param_Angle)を指定します．
- max_angle<br>
  メーター数値が最大の時の針の[角度](#Param_Angle)を指定します．
- value<br>
  針が指す数値を 0～1 の範囲で指定します．
- color<br>
  針の[カラーコード](#Param_ColorCode)を指定します．
- width<br>
  針の線の太さを指定します．

### <a id="TOC--100"></a>返り値

返り値はありません．

### <a id="TOC--101"></a>解説

円形メーター用の針を描画します．<br>

メーターの針が指す数値 (value) は 0～1 の範囲で指定します．すなわち value が 1 の時に針は max_angle の[角度](#Param_Angle)を指すことになります．例えば最大 180km/h のスピードメータを描画したい場合，value には [Log.Speed](#Log_Speed) / 180 を指定します．<br>

r2 にはマイナスの値を指定できます．この場合，中心座標の反対側まで伸びる針を描画します．

<a id="Image_DrawPolygon"></a>

---

## <a id="TOC--102"></a>多角形の描画

**image.DrawPolygon**( points, color [, flag] )<br>

### <a id="TOC--103"></a>パラメータ

- points<br>
  多角形の頂点の x, y 座標を格納した，配列を指定します．
- color<br>
  多角形を描画する色の[カラーコード](#Param_ColorCode)を指定します．
- flag<br>
  下記のいずれかの値を指定します．
  | DRAW_FILL | ：多角形の内部を塗りつぶします |
  | --- | --- |
  | DRAW_NOCLOSE | ：points で指定された開始座標と終了座標を結ぶ直線を描画しません |

### <a id="TOC--104"></a>返り値

返り値はありません．

### <a id="TOC--105"></a>解説

DrawPolygon() は，直線で構成される多角形を描画します．<br>

多角形の頂点の x, y 座標を格納した配列を作成し，points に指定します．配列の要素数は必ず偶数個にし，配列の 2n 番目の要素に x 座標，2n+1 番目の要素に y 座標を格納します．

例: 菱型を描画します

```
var Points = [
// x座標  y座標
     10, 20,  // 頂点1
     20, 10,  // 頂点2
     10,  0,  // 頂点3
      0, 10,  // 頂点4
];
image.DrawPolygon( Points, 0xFFFFFF, DRAW_FILL );
```

<a id="Object_Font"></a>

---

# <a id="TOC-Font-"></a>Font オブジェクト

## <a id="TOC--134"></a>一覧

| コンストラクタ |  |
| --- | --- |
| [Font( font_name, size [, attr] )](#Font_Font) | フォントを作成します |
| プロパティ |  |
| [Height](#Font_Height) | フォントの高さ |
| メソッド |  |
| [Dispose()](#Font_Dispose) | Font オブジェクトを明示的に破棄します |
| [GetTextWidth( string )](#Font_GetTextWidth) | 文字列を表示した時の横幅を取得します |

<a id="Font_Font"></a>

---

## <a id="TOC--135"></a>コンストラクタ

font = new **Font**( font_name, size [, attr] )<br>

### <a id="TOC--136"></a>パラメータ

- font_name<br>
        フォント名を指定します．
- size<br>
        フォントサイズを指定します．
- attr<br>
        フォントの修飾情報を指定します．以下のパラメータの幾つかを `|' (OR 演算子) でつなげて指定します．<br>
        省略時は，0 を指定したものとみなされます．
  | FONT_BOLD | ：フォントを太字にします． |
  | --- | --- |
  | FONT_ITALIC | ：フォントを斜体にします． |
  | FONT_OUTLINE | ：フォントを縁取りにします． |
  | FONT_FIXED | ：プロポーショナルフォントを，強制的に固定幅として扱います． |
  | FONT_NOANTIALIAS | ：フォントをなめらかにする処理 (アンチエイリアス) を無効にし，フォント描画を高速化します． |

### <a id="TOC--137"></a>解説

指定されたフォント・サイズでフォントを作成します．DrawText() 等，文字列を描画するメソッドに作成したフォントオブジェクトを渡します．

プロポーショナルフォントは各文字の幅が違うため，複数の文字列を縦に並べた場合綺麗に揃わない場合があります．その場合は attr に FONT_FIXED を指定してください．

attr に FONT_NOANTIALIAS を指定した場合，文字のギザギザが目立つようになりますが，描画処理は高速になります．

日本語を正しく表示するためには，日本語フォント名を指定する必要があります．<br>

また "FixedSys" 等，一部のフォントは使用できないことがわかっています．DrawText 等で全く表示されない場合は，他のフォントを試してください．

<a id="Font_Height"></a>

---

## <a id="TOC--138"></a>フォントの高さ取得

font.**Height**<br>

そのフォントの高さ (空白部分を含む) を取得します．<br>

<a id="Font_Dispose"></a>

---

## <a id="TOC-Font-1"></a>Font オブジェクトの明示的な破棄

font.**Dispose**()<br>

### <a id="TOC--139"></a>パラメータ

パラメータはありません．

### <a id="TOC--140"></a>返り値

返り値はありません．

### <a id="TOC--141"></a>解説

Font オブジェクトを明示的に破棄します．<br>

JavaScript は，使用されなくなったオブジェクトは自動的に破棄されますが，メモリ節約のためにスクリプトで使用されなくなった時に，明示的に破棄することをおすすめします．

<a id="Font_GetTextWidth"></a>

---

## <a id="TOC--142"></a>文字列の描画時の幅取得

font.**GetTextWidth**( string )<br>

### <a id="TOC--143"></a>パラメータ

- string<br>
        幅を取得する文字列を指定します．

### <a id="TOC--144"></a>返り値

横幅をピクセル数で返します．

### <a id="TOC--145"></a>解説

Vsd.DrawTextAlign / Vsd.DrawText 等で，font で指定したフォントで文字列 string を描画した時の横幅 (空白部分を含む) を取得します．
<a id="Object_File"></a>

---

# <a id="TOC-File-"></a>File オブジェクト

## <a id="TOC--146"></a>一覧

| コンストラクタ |  |
| --- | --- |
| [File()](#Font_File) | ファイル オブジェクトを作成します |
| メソッド |  |
| [Dispose()](#File_Dispose) | File オブジェクトを明示的に破棄します |
| [Open( file, mode )](#File_Open) | ファイルをオープンします |
| [Close()](#File_Close) | ファイルをクローズします |
| [ReadLine()](#File_ReadLine) | テキストファイルを 1行読込みます |
| [Seek( offset, whence )](#File_Seek) | ファイルの読み書きオフセットの位置を変更します |
| [IsEOF()](#File_IsEOF) | ファイルが終端 (EOF) に達したかを調べます |
| [ReadChar()](#File_ReadBin) | 8bit 符号付き整数をリードします |
| [ReadUChar()](#File_ReadBin) | 8bit 符号無し整数をリードします |
| [ReadShortL()](#File_ReadBin) | 16bit 符号付き整数をリードします |
| [ReadUShortL()](#File_ReadBin) | 16bit 符号無し整数をリードします |
| [ReadIntL()](#File_ReadBin) | 32bit 符号付き整数をリードします |
| [ReadUIntL()](#File_ReadBin) | 32bit 符号無し整数をリードします |
| [ReadFloat()](#File_ReadBin) | 単精度浮動小数をリードします |
| [ReadDouble()](#File_ReadBin) | 倍精度浮動小数をリードします |
| [ReadShortB()](#File_ReadBin) | 16bit 符号付き整数をリードします |
| [ReadUShortB()](#File_ReadBin) | 16bit 符号無し整数をリードします |
| [ReadIntB()](#File_ReadBin) | 32bit 符号付き整数をリードします |
| [ReadUIntB()](#File_ReadBin) | 32bit 符号無し整数をリードします |
| [WriteChar( num )](#File_WriteBin) | 8bit 符号付き整数をライトします |
| [WriteDouble( num )](#File_WriteBin) | 倍精度浮動小数をライトします |
| [WriteFloat( num )](#File_WriteBin) | 単精度浮動小数をライトします |
| [WriteIntB( num )](#File_WriteBin) | 32bit 符号付き整数をライトします |
| [WriteIntL( num )](#File_WriteBin) | 32bit 符号付き整数をライトします |
| [WriteLine( str )](#File_WriteLine) | 文字列をライトします |
| [WriteShortB( num )](#File_WriteBin) | 16bit 符号付き整数をライトします |
| [WriteShortL( num )](#File_WriteBin) | 16bit 符号付き整数をライトします |
| [ZipNextFile()](#File_ZipNextFile) | zip 書庫内の次のファイルをオープンします |

<a id="Font_File"></a>

---

## <a id="TOC--147"></a>コンストラクタ

file = new **File**()<br>

### <a id="TOC--148"></a>パラメータ

パラメータはありません．

### <a id="TOC--149"></a>解説

ファイル オブジェクトを作成します．<br>

ファイルのオープン自体は Open メソッドで行います．

<a id="File_Dispose"></a>

---

## <a id="TOC-File-1"></a>File オブジェクトの明示的な破棄

file.**Dispose**()<br>

### <a id="TOC--150"></a>パラメータ

パラメータはありません．

### <a id="TOC--151"></a>返り値

返り値はありません．

### <a id="TOC--152"></a>解説

File オブジェクトを明示的に破棄します．同時に開かれていたファイルは閉じられます．<br>

JavaScript は，使用されなくなったオブジェクトは自動的に破棄されますが，メモリ節約のためにスクリプトで使用されなくなった時に，明示的に破棄することをおすすめします．

<a id="File_Open"></a>

---

## <a id="TOC--153"></a>ファイルを開く

file.**Open**( file, mode )<br>

### <a id="TOC--154"></a>パラメータ

- file<br>
        開くファイル名を指定します．
- mode<br>
            ファイルオープン時のモードを指定します．
  | "r" | ：テキストモードで読込みファイルとして開きます |
  | --- | --- |
  | "rb" | ：バイナリモードで読込みファイルとして開きます |
  | "zrb" | ：gzip ファイルをバイナリモードで読込みファイルとして開きます．gzip で圧縮されたファイルを展開しながらリードします． |
  | "Zrb" | ：zip ファイルをバイナリモードで読込みファイルとして開きます．zip で圧縮されたファイルを展開しながらリードします． |
  | "w" | ：テキストモードで書込みファイルとして開きます |
  | "wb" | ：バイナリモードで書込みファイルとして開きます |
  | "zwb" | ：gzip ファイルをバイナリモードで書込みファイルとして開きます．書込みデータを gzip で圧縮しながら書き込みます． |

### <a id="TOC--155"></a>返り値

成功した場合は 0 を返します．

### <a id="TOC--156"></a>解説

ファイルを開きます．<br>

テキスト形式のログをリードする場合はテキストモードで，バイナリ形式のログをリードする場合はバイナリモードで開きます．

zip モードでオープンしたファイルは，リードしかサポートされないため，ライト系のメソッドは実行できません．また Seek() は実行できません．<br>

zip 書庫内には複数のファイルが格納されているため，書庫内のファイルを順次オープンするために [ZipNextFile()](#File_ZipNextFile) の実行が必要です．詳細は [ZipNextFile()](#File_ZipNextFile) の解説を参照してください．

<a id="File_Close"></a>

---

## <a id="TOC--157"></a>ファイルを閉じる

file.**Close**()<br>

### <a id="TOC--158"></a>パラメータ

パラメータはありません．

### <a id="TOC--159"></a>返り値

返り値はありません．

### <a id="TOC--160"></a>解説

ファイルをクローズします．
<a id="File_ReadLine"></a>

---

## <a id="TOC-1-1"></a>テキストファイルを 1行読む

file.**ReadLine**()<br>

### <a id="TOC--161"></a>パラメータ

パラメータはありません．

### <a id="TOC--162"></a>返り値

読み込んだ文字列を返します．

### <a id="TOC--163"></a>解説

テキストファイルを 1行読みます．
<a id="File_WriteLine"></a>

---

## <a id="TOC--164"></a>文字列を書き込む

file.**WriteLine**( str )

### <a id="TOC--165"></a>パラメータ

- str<br>
        ファイルに書き込む文字列を指定します．

### <a id="TOC--166"></a>返り値

ファイルに書き込んだバイト数を返します．<br>

エラー時は 0 以下の値が返ります．

### <a id="TOC--167"></a>解説

文字列をファイルに書き込みます．<br>

文字列の最後後に改行は自動的には**付加されません**．
<a id="File_Seek"></a>

---

## <a id="TOC--168"></a>ファイルアクセス位置の移動

file.**Seek**( offset, whence )<br>

### <a id="TOC--169"></a>パラメータ

- offset<br>
        whence で指定された位置からのオフセット位置を指定します．
- whence<br>
            ファイル位置の基準となる位置を指定します．
  | SEEK_SET | ：オフセットは offset 位置にセットされます |
  | --- | --- |
  | SEEK_CUR | ：オフセットは現在位置に offset バイトを足した位置に設定されます |
  | SEEK_END | ：オフセットはファイルのサイズに offset バイトを足した位置に設定されます |

### <a id="TOC--170"></a>返り値

成功すると 0 を返します．

### <a id="TOC--171"></a>解説

ファイルのアクセス位置を変更します．<br>

Seek() メソッド実行直後は，IsEOF() の返り値は常に 0 になります．<br>

zip モードでオープンしたファイルは Seek() は実行できません．
<a id="File_IsEOF"></a>

---

## <a id="TOC-EOF-"></a>ファイルの EOF 状態の取得

file.**IsEOF**()<br>

### <a id="TOC--172"></a>パラメータ

パラメータはありません．

### <a id="TOC--173"></a>返り値

ファイルが終端に達している場合，0 以外を返します．

### <a id="TOC--174"></a>解説

ファイルが終端に達しているかどうかを調べます．<br>

Seek() メソッドを実行直後に IsEOF() メソッドを実行した場合は，必ず 0 が返されます．

<a id="File_ReadBin"></a>

---

## <a id="TOC--175"></a>バイナリデータを読む

file.**ReadChar**()<br>

file.**ReadUChar**()<br>

file.**ReadShortL**()<br>

file.**ReadUShortL**()<br>

file.**ReadShortB**()<br>

file.**ReadUShortB**()<br>

file.**ReadIntL**()<br>

file.**ReadUIntL**()<br>

file.**ReadIntB**()<br>

file.**ReadUIntB**()<br>

file.**ReadFloat**()<br>

file.**ReadDouble**()<br>

### <a id="TOC--176"></a>パラメータ

パラメータはありません．

### <a id="TOC--177"></a>返り値

読み込んだ数値を返します．

### <a id="TOC--178"></a>解説

各メソッドごとに規定されたバイト数のデータを読込み，それを数値に変換します．<br>

各メソッドごとのバイト数・符号・エンディアンは以下のとおりです．

| メソッド | データ種別 | バイト数 | エンディアン |
| --- | --- | --- | --- |
| ReadChar | 符号有り整数 | 1 | - |
| ReadUChar | 符号無し整数 | 1 | - |
| ReadShortL | 符号有り整数 | 2 | little |
| ReadUShortL | 符号無し整数 | 2 | little |
| ReadShortB | 符号有り整数 | 2 | big |
| ReadUShortB | 符号無し整数 | 2 | big |
| ReadIntL | 符号有り整数 | 4 | little |
| ReadUIntL | 符号無し整数 | 4 | little |
| ReadIntB | 符号有り整数 | 4 | big |
| ReadUIntB | 符号無し整数 | 4 | big |
| ReadFloat | 単精度浮動小数 | 4 | little |
| ReadDouble | 倍精度浮動小数 | 8 | little |

<a id="File_WriteBin"></a>

---

## <a id="TOC--179"></a>バイナリデータを書き込む

file.**WriteChar**( num )<br>

file.**WriteShortL**( num )<br>

file.**WriteShortB**( num )<br>

file.**WriteIntL**( num )<br>

file.**WriteIntB**( num )<br>

file.**WriteFloat**( num )<br>

file.**WriteDouble**( num )<br>

### <a id="TOC--180"></a>パラメータ

- num<br>
        ファイルに書き込む数値を指定します．

### <a id="TOC--181"></a>返り値

ファイルに書き込んだバイト数を返します．<br>

エラー時は 0 以下の値が返ります．

### <a id="TOC--182"></a>解説

数値をバイナリデータに変換し，各メソッドごとに指定された規定されたバイト数のデータをファイルに書き込みます．<br>

各メソッドごとのバイト数・符号・エンディアンは以下のとおりです．

| メソッド | データ種別 | バイト数 | エンディアン |
| --- | --- | --- | --- |
| WriteChar | 整数 | 1 | - |
| WriteShortL | 整数 | 2 | little |
| WriteShortB | 整数 | 2 | big |
| WriteIntL | 整数 | 4 | little |
| WriteIntB | 整数 | 4 | big |
| WriteFloat | 単精度浮動小数 | 4 | little |
| WriteDouble | 倍精度浮動小数 | 8 | little |

<a id="File_ZipNextFile"></a>

---

## <a id="TOC-zip-"></a>zip 書庫内の次のファイルをオープンする

file.**ZipNextFile**()<br>

### <a id="TOC--183"></a>パラメータ

パラメータはありません．

### <a id="TOC--184"></a>返り値

オープンされた zip 書庫内のファイル名を返します．<br>

それ以上書庫内にファイルがない場合は "" を返します．

### <a id="TOC--185"></a>解説

zip 書庫内の最初・次のファイルをオープンし，ReadLine() 等が実行できる状態にします．

zip ファイルを zip モードで Open() した後，最初に ZipNextFile() を実行する必要があります．ZipNextFile() 実行後は，通常のリード系メソッドや IsEOF() を実行できます．<br>

書庫内の一つのファイル処理が終わった後，書庫内の次のファイル処理に進むために ZipNextFile() を実行します．<br>

ZipNextFile() はオープンした書庫内ファイル名を返すため，処理したい目的のファイルかどうかを判断することができます．<br>

zip 書庫内の個々のファイルに対するクローズ操作はありません．

以下に，zip 書庫内の *.txt ファイルの内容をすべてコンソールに出力する例を示します．

```
var file = new File();
file.Open( "test.zip", "Zrb" );  // zip モードでオープン

var filename;

// zip 書庫内のファイルごとに処理を行う
while( filename = file.ZipNextFile()){

  // 拡張子が .txt か判定する
  if( filename.match( /\.txt$/i )){

    // 書庫内の 1つのファイルが EOF になるまで，内容をコンソールに出力
    while( !file.IsEOF()) Print( file.ReadLine());
  }
}
file.Close();
```

---

# <a id="TOC--190"></a>パラメータについての補足

<a id="Param_ColorCode"></a>

## <a id="TOC--191"></a>カラーコード

カラーコードは，16進数 8桁で以下のフォーマットで指定します．

0xAARRGGBB

一般的なカラーコードに加えて，アルファ値 (透明度) を指定できます．<br>

AA はアルファ値を 0x00～0xFF で指定します．0x00 は完全な不透明，0xFF は完全な透明です．アルファ値が 0x00 の時はそれを省略した 0xRRGGBB 形式で記述できます．アルファ値が 0x00・0xFF 以外の場合，処理が重くなるので多用は避けるべきです．<br>

RR, GG, BB は，それぞれ赤・緑・青を 0x00～0xFF で指定します．

例:<br>

0xFFFFFF : 白<br>

0x80FF0000 : 50% の透明度の赤<br>

0 : 16進数で 0x000000，つまり黒

<a id="Param_Angle"></a>

## <a id="TOC--192"></a>角度指定

角度を指定するパラメータには，度単位の数値を指定します．時計の針で言う所の 3時が 0度であり，時計回りに角度が増加します．<br>

[![](angle.png?height=180&width=200)](angle.png)

<a id="Param_Align"></a>

## <a id="TOC--193"></a>アライメント指定

アライメント指定を持つメソッドでは，
文字列や図形等が描画される範囲を長方形とみなした時 (例えば，文字列であれば文字列の横幅×文字高さを長方形とみなす)，指定された x, y 座標に対し長方形をどのように配置するかを指定することができます．<br>

以下のパラメータの幾つかを `|' (OR 演算子) でつなげて指定します．

| ALIGN_LEFT | ：x 座標が長方形の左端になるよう配置します |
| --- | --- |
| ALIGN_HCENTER | ：x 座標が長方形の幅中央になるよう配置します |
| ALIGN_RIGHT | ：x 座標が長方形の右端になるよう配置します |
| ALIGN_TOP | ：y 座標が長方形の上端になるよう配置します |
| ALIGN_VCENTER | ：y 座標が長方形の高さ中央になるよう配置します |
| ALIGN_BOTTOM | ：y 座標が長方形の下端になるよう配置します |

[![](align.png?height=133&width=320)](align.png)

<a id="Param_ObjParam"></a>

## <a id="TOC--194"></a>オブジェクトによるパラメータ一括指定

ここでは，パラメータをオブジェクトで指定するメソッドの，オブジェクト作成，使用方法を説明します．<br>

具体的なパラメータは，一つのオブジェクトに全て格納し，メソッドにはそのオブジェクトを指定します．オブジェクトは Initialize() 内で 1回だけ作成するのが良いです．

以下に，DrawGoogleMaps() の例を示します．

```
function Initialize(){

    // パラメータ作成
    GoogleMapsParam = {
        APIKey: "abcdefg",
        Zoom: 14,
        Maptype: "roadmap",
        X:      0,
        Y:      0,
        Width:  400,
        Height: 300,
        IndicatorSize:  12 * Scale,
        IndicatorColor: 0x0080FF,
        UpdateTime:     1000,
        UpdateDistance: 5,
    };
    ...
}

function Draw(){
    // Google マップ描画
    Vsd.DrawGoogleMaps( GoogleMapsParam );
    ...
}
```
