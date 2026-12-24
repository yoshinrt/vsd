//*** 初期化処理 ************************************************************

function Initialize(){
	// 使用する画像・フォントの宣言
	Scale = Vsd.Height / 720;
	
	FontS = new Font("Impact", 24 * Scale, FONT_FIXED);
	FontM = new Font("Impact", 36 * Scale, FONT_FIXED);
	FontM_Outline = new Font("Impact", 36 * Scale, FONT_FIXED | FONT_OUTLINE);
	
	// 座標等を予め計算しておく
	MeterR = 150 * Scale;
	MeterX	= MeterRight ? Vsd.Width  - MeterR * 2 : 0;
	MeterY	= Vsd.Height - MeterR * 2;
	
	MeterParam = {
		X:			MeterX + MeterR,
		Y:			MeterY + MeterR,
		R:			MeterR,
		Line1Len:	MeterR * 0.1,
		Line1Width:	2,
		Line1Color:	0xFFFFFF,
		Line1Cnt:	12,
		Line2Len:	MeterR * 0.05,
		Line2Width:	1,
		Line2Color:	0xFFFFFF,
		Line2Cnt:	2,
		NumR:		MeterR * 0.75,
		FontColor:	0xFFFFFF,
		Font:		FontM,
		MinAngle:	135,
		MaxAngle:	45,
		MinVal:		0,
		MaxVal:		0,	// 暫定
	};
	
	// スピードグラフサイズ計算
	SpdX1 = MeterRight ? 8 : 300 * Scale * 1.1;
	SpdX2 = MeterRight ? Vsd.Width - 300 * Scale * 1.1 : Vsd.Width - 8;
	SpdY1 = Vsd.Height - 300 * Scale;
	SpdY2 = Vsd.Height - 8;
	
	// スピードメータ用最高速計算
	if(Log.Max.Tacho > 0){
		MaxTacho			= Math.ceil(Log.Max.Tacho / 1000) * 1000;
		MeterParam.MaxVal	= ~~(MaxTacho / 1000);
		MeterParam.NumR		= MeterR * 0.80;
	}else{
		MaxSpeed			= Math.ceil(Log.Max.Speed / 10) * 10;
		MeterParam.MaxVal	= MaxSpeed;
	}
	
	// 走行軌跡
	TrackMapParam = {
		X1: 0,
		Y1: 0,
		X2: 500 * Scale,
		Y2: 300 * Scale,
		Flag: ALIGN_HCENTER | ALIGN_VCENTER | DRAW_SATELLITE,
		Width: 3 * Scale,
		R: 6 * Scale,
		ColorIndicator: 0xFF0000,
		Color0G: 0xFFFF00,
		ColorPlus: 0x00FF00,
		ColorMinus: 0xFF0000
	};
	
	// グラフ用パラメータ生成
	GraphParam = [
		"Speed",	"%.0f km/h",	0x00FFFF,
		"Tacho",	"%.0f rpm",		0xFF4000,
	//	"Accel",	"%.0f %%",		0x00FF00,
		"Gx",		"%.2f G[lat]",	0x00FF00,
		"Gy",		"%.2f G[lon]",	0xFF00FF,
	];
}

//*** メーター描画処理 ******************************************************

function Draw(){
	Vsd.DrawCircle(MeterParam.X, MeterParam.Y, MeterR, 0x80404040, DRAW_FILL);
	
	if(Log.Max.Tacho > 0){
		MeterParam.Line1Color =
		MeterParam.Line2Color =
		MeterParam.FontColor = Log.Tacho > REV_LIMIT && (Vsd.FrameCnt & 0x2) ? 0xFF0000 : 0xFFFFFF;
		
		// タコメーター目盛り描画
		Vsd.DrawRoundMeterScale(MeterParam);
		
		// ギア
		Vsd.DrawRect(
			MeterParam.X - MeterR * 0.09, MeterParam.Y - MeterR * 0.48,
			MeterParam.X + MeterR * 0.09, MeterParam.Y - MeterR * 0.22,
			0xFF4000, DRAW_FILL
		);
		
		Vsd.DrawTextAlign(
			MeterParam.X, MeterParam.Y - MeterR * 0.35,
			ALIGN_HCENTER | ALIGN_VCENTER,
			GetGear(Log.Tacho / Log.Speed), FontM, 0
		);
	}else{
		// スピードメーター目盛り描画
		Vsd.DrawRoundMeterScale(MeterParam);
	}
	
	// G スネーク・数値
	if(Log.Gx !== undefined){
		Vsd.DrawGSnake(	MeterParam.X, MeterParam.Y, MeterR / 1.5, 5, 2, 0x00FF00, 0x008000);
		var Accel = Math.sqrt(Log.Gx * Log.Gx + Log.Gy * Log.Gy).toFixed(1) + "G";
		Vsd.DrawText(
			MeterParam.X - FontS.GetTextWidth(Accel) / 2, MeterParam.Y + MeterR / 2 - FontS.Height,
			Accel, FontS, 0xFFFFFF
		);
	}
	
	// スピード数値表示
	var Speed = ~~Log.Speed;
	if     (Speed <  10) Speed = "  " + Speed;
	else if(Speed < 100) Speed = " "  + Speed;
	
	Vsd.DrawText(
		MeterParam.X - FontM.GetTextWidth(Speed) / 2, MeterParam.Y + MeterR / 2,
		Speed, FontM, 0xFFFFFF
	);
	
	if(Log.Max.Tacho > 0){
		// タコメーター針
		Vsd.DrawNeedle(
			MeterParam.X, MeterParam.Y, MeterR * 0.95, 0,
			135, 45, Log.Tacho / MaxTacho, 0xFF0000, 3
		);
	}else{
		// スピードメーター針
		Vsd.DrawNeedle(
			MeterParam.X, MeterParam.Y, MeterR * 0.95, 0,
			135, 45, Log.Speed / MaxSpeed, 0xFF0000, 3
		);
	}
	
	// アクセル
	if(Vsd.MaxAccel > 0){
		Vsd.DrawLine(
			MeterParam.X - MeterR * 0.45,
			MeterParam.Y + MeterR * 0.75,
			MeterParam.X + MeterR * 0.45,
			MeterParam.Y + MeterR * 0.75,
			0x404040, 4 * Scale
		);
		Vsd.DrawLine(
			MeterParam.X - MeterR * 0.45,
			MeterParam.Y + MeterR * 0.75,
			MeterParam.X + MeterR * 0.45 * (2 * Vsd.Accel / Vsd.MaxAccel - 1),
			MeterParam.Y + MeterR * 0.75,
			0x00C0C0, 4 * Scale
		);
	}
	
	// 走行軌跡
	Vsd.DrawTrackMap(TrackMapParam);
	
	// ラップタイム
	Vsd.DrawLapTime(Vsd.Width - 1, 0, ALIGN_TOP | ALIGN_RIGHT, FontM_Outline);
	
	// グラフ
	Vsd.DrawGraph(SpdX1, SpdY1, SpdX2, SpdY2, FontM, GRAPH_VTILE, GraphParam);
}
