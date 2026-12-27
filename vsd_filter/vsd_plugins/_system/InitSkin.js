"use strict";

Include("_system/common.js");
Include("_user_config.js");

//****************************************************************************

const DRAW_FILL			= 1 << 0;
const DRAW_NOCLOSE		= 1 << 1;
const FONT_BOLD			= 1 << 0;
const FONT_ITALIC		= 1 << 1;
const FONT_OUTLINE		= 1 << 2;
const FONT_FIXED		= 1 << 3;
const FONT_NOANTIALIAS	= 1 << 4;
const ALIGN_LEFT		= 0;
const ALIGN_TOP			= 0;
const ALIGN_HCENTER		= 1 << 0;
const ALIGN_RIGHT		= 1 << 1;
const ALIGN_VCENTER		= 1 << 2;
const ALIGN_BOTTOM		= 1 << 3;
const DRAW_MAP_START	= 1 << 4;
const DRAW_LOADMAP		= 1 << 5;
const DRAW_SATELLITE	= 1 << 6;
const LMS_HORIZONTAL	= 0;
const LMS_VERTICAL		= 1 << 4
const GRAPH_HTILE		= 1 << 30;
const GRAPH_VTILE		= 1 << 31;

const HTTP_ASYNC				= 1 << 0;
const HTTP_STATUS_IDLE			= 0;
const HTTP_STATUS_LOADING		= 1;
const HTTP_STATUS_COMPLETED		= 2;
const HTTP_STATUS_FAILED		= 3;
const HTTP_STATUS_CANCELLED		= 4;

//****************************************************************************

function GetGear(GearRatio){
	var Gear;
	for(Gear = 1; Gear < GEAR_RATIO.length; ++Gear){
		if(GearRatio > (GEAR_RATIO[Gear - 1] + GEAR_RATIO[Gear]) / 2){
			break;
		}
	}
	return Gear;
}

//*** グラフ描画 *************************************************************

Vsd.MakeGraphParam = function(params){
	for(var i = 0; i < params.length;){
		if(Log[params[i]] === undefined){
			params.splice(i, 3);	// データがない要素を削除
		}else{
			i += 3;
		}
	}
}

Vsd.DrawGraph = function(x1, y1, x2, y2, font, flags, params){
	// グラフを表示しない条件
	if(!Vsd.Config_graph) return;
	
	if(params.Adjust === undefined){
		Vsd.MakeGraphParam(params);
		params.Adjust = true;
	}
	
	var GrpNum = ~~(params.length / 3);
	var Width  = x2 - x1 + 1;
	var Height = y2 - y1 + 1;
	
	var X1 = x1;
	var X2 = (flags & GRAPH_HTILE) ? x1 - 1 : x2;
	var Y1 = y1;
	var Y2 = (flags & GRAPH_VTILE) ? y1 - 1 : y2;
	
	for(var i = 0; i < GrpNum; ++i){
		if(flags & GRAPH_HTILE){
			X1 = X2 + 1;
			X2 = x1 - 1 + ~~(Width * (i + 1) / GrpNum);
		}else if(flags & GRAPH_VTILE){
			Y1 = Y2 + 1;
			Y2 = y1 - 1 + ~~(Height * (i + 1) / GrpNum);
		}
		
		Vsd.DrawGraphSingle(
			X1, Y1, X2, Y2,
			params[i * 3 + 0],	// key
			params[i * 3 + 1],	// unit
			font,					// font
			params[i * 3 + 2]		// color
		);
	}
}

//*** Google Map 描画 ********************************************************

function GetAPIKey(keys, prefix){
	if(keys === undefined || keys[0] == "") return "";
	return prefix + keys[(Vsd.FrameCnt >> 16) % keys.length];
}

Vsd.DrawGoogleMaps = function(param){
	if(Log.Longitude === undefined) return;
	
	// 一番最初の地図データを同期モードで取得
	if(param.MapImg === undefined){
		param.Scale  = param.Scale == 2 ? 2 : 1;
		
		param.GMapURL = "http://maps.googleapis.com/maps/api/staticmap?sensor=false&language=ja" +
			(GoogleAPIKey[0] != '' ? "&key=" + GoogleAPIKey[0] : '') +
			(param.Scale == 2 ? "&scale=2" : "") +
			"&maptype=" + param.Maptype +
			"&zoom=" + param.Zoom +
			"&size=" + ~~(param.Width / param.Scale) + "x" + ~~(param.Height / param.Scale) +
			"&center=";
		
		param.MapImg		= new Image(param.GMapURL + Log.Latitude + "," + Log.Longitude);
		param.Dir			= Log.Direction;
		param.Time			= Vsd.DateTime;
		param.DispLong		= param.Long 	= Log.Longitude;
		param.DispLati		= param.Lati 	= Log.Latitude;
		param.Distance		= Log.Distance;
	}
	
	// 次のマップデータ取得が完了した
	if(
		param.MapImgNext !== undefined &&
		param.MapImgNext.Status == HTTP_STATUS_COMPLETED
	){
		param.MapImg.Dispose();
		param.MapImg		= param.MapImgNext;
		param.MapImgNext	= undefined;
		param.Dir			= param.NextDir;
		param.DispLong		= param.Long;
		param.DispLati		= param.Lati;
	}
	
	// ピクセル移動量を計算  参考: http://hosohashi.blog59.fc2.com/blog-entry-5.html
	var PixLong = (Log.Longitude - param.DispLong) / 180 * (1 << (7 + param.Zoom));
	var sin_pic = Math.sin(Math.PI / 180 * param.DispLati);
	var sin_now = Math.sin(Math.PI / 180 * Log.Latitude);
	var PixLati = (
		Math.log((1 + sin_pic) / (1 - sin_pic)) -
		Math.log((1 + sin_now) / (1 - sin_now))
	) / Math.PI * (1 << (7 - 1 + param.Zoom));
	
	Vsd.PutImage(param.X, param.Y, param.MapImg);
	
	Vsd.DrawCarIndicator(
		param.X + param.Width  / 2 + PixLong,
		param.Y + param.Height / 2 + PixLati,
		Log.Direction, param.IndicatorSize, param.IndicatorColor
	);
	
	// 次のマップデータを非同期モードで取得
	if(
		param.MapImgNext === undefined &&
		Math.abs(param.Time - Vsd.DateTime) >= param.UpdateTime &&
		(PixLong * PixLong + PixLati * PixLati) >= param.UpdateDistance * param.UpdateDistance
	){
		param.MapImgNext = new Image(
			param.GMapURL + Log.Latitude + "," + Log.Longitude,
			HTTP_ASYNC
		);
		param.Time			= Vsd.DateTime;
		param.Long			= Log.Longitude;
		param.Lati			= Log.Latitude;
		param.NextDir		= Log.Direction;
	}
}

// 自車マーク描画
Vsd.DrawCarIndicator = function(cx, cy, angle, size, color){
	angle *= Math.PI / 180;
	var cos = Math.cos(angle) * size;
	var sin = Math.sin(angle) * size;
	
	var apex = [
		0, -1,
		0.707, 0.707,
		0, 0.25,
		-0.707, 0.707,
	];
	
	// 回転 + x,y 座標加算
	for(var i = 0; i < apex.length; i += 2){
		var x = cx + apex[i] * cos - apex[i + 1] * sin;
		var y = cy + apex[i] * sin + apex[i + 1] * cos;
		apex[i] = x;
		apex[i + 1] = y;
	}
	
	Vsd.DrawPolygon(apex, color, DRAW_FILL);
	Vsd.DrawCircle(cx, cy, size, color);
}

//*** Geocoding 処理 *********************************************************

Vsd.Geocoding = function(param){
	// XMLHttpRequest 作成
	if(param.HttpRequest === undefined){
		param.HttpRequest = new HttpClient;
		param.Address = "(取得中...)";
		param.Result = undefined;
		param.PrevTime = -0x60000000;
	}
	
	// HTTP リクエスト完了
	if(param.HttpRequest.Status == HTTP_STATUS_COMPLETED && param.HttpRequest.HttpStatus === 200){
		const data = JSON.parse(param.HttpRequest.Text);
		param.Address = data.display_name;
	}
	
	// リクエスト送信
	if(
		(
			param.HttpRequest.Status == HTTP_STATUS_IDLE ||
			param.HttpRequest.Status == HTTP_STATUS_COMPLETED
		) &&
		Math.abs(param.PrevTime - Vsd.FrameCnt / Vsd.FramePerSecond * 1000) >= param.UpdateTime
	){
		param.HttpRequest.Request(
			`https://nominatim.openstreetmap.org/reverse?lat=${Log.Latitude}&lon=${Log.Longitude}&format=json`,
			HTTP_ASYNC
		);
		param.PrevTime = Vsd.FrameCnt / Vsd.FramePerSecond * 1000;
	}
	
	return param.Address;
}

//*** OpenStreetMap 描画 *****************************************************

Vsd.DrawRoadMap = function(param){
	if(Log.Longitude === undefined){
		NoMap(param.X, param.Y, param.X + param.Width - 1, param.Y + param.Height - 1);
		return;
	}
	
	if(param.MapImg === undefined){
		param.MapImg = [];
		
		if(param.PrefetchFrame === undefined) param.PrefetchFrame = 30;
		if(param.PathColor === undefined) param.PathColor = -1;
		if(param.Maptype === undefined) param.Maptype = "openstreetmap";
		
		if(param.Maptype == "openstreetmap"){
			param.TileSize = 256;
			param.TileZoom = param.Zoom;
			param.GetUrl = function(x, y, z){
				return `http://${String.fromCharCode(0x61 + ~~(Math.random() * 3))}.tile.openstreetmap.org/${z}/${x}/${y}.png`;
			}
		}else if(param.Maptype == "satellite"){
			param.TileSize = 256;
			param.TileZoom = param.Zoom;
			
			param.GetUrl = function(x, y, z){
				return `https://cyberjapandata.gsi.go.jp/xyz/seamlessphoto/${z}/${x}/${y}.jpg`;
			}
		}else if(param.Maptype == "roadmap"){
			// GoogleMaps でも表示できるけど地図の著作権的に隠しモード
			param.TileSize = 512;
			param.TileZoom = param.Zoom - 1;
			param.GMapURL = "http://maps.googleapis.com/maps/api/staticmap?sensor=false&language=ja" +
				(GoogleAPIKey[0] != '' ? "&key=" + GoogleAPIKey[0] : '') +
				"&maptype=" + param.Maptype +
				"&zoom=" + (param.TileZoom + 1) +
				"&size=512x512&center=";
		}else{
			MessageBox(`不明な Maptype: ${param.Maptype}`);
		}
	}
	
	// タイル先読み
	if(Vsd.FrameCnt != param.FrameCnt){
		for(var i = 0; i < param.PrefetchFrame; ++i){
			FetchMapTile(Vsd.FrameCnt + i, param);
		}
		param.FrameCnt = Vsd.FrameCnt;
	}
	
	FetchMapTile(Vsd.FrameCnt + param.PrefetchFrame, param);
	++param.FrameCnt;
	
	// タイル番号，タイル内 x,y 座標を求める
	var PosX = Lng2Tile(Log.Longitude, param.TileZoom); var TileX = ~~PosX;
	var PosY = Lat2Tile(Log.Latitude,  param.TileZoom); var TileY = ~~PosY;
	PosX = ~~((PosX - TileX) * param.TileSize);
	PosY = ~~((PosY - TileY) * param.TileSize);
	
	var TileStX = ~~(((param.Width >> 1) - PosX + param.TileSize - 1) / param.TileSize);
	var OffsStX = TileStX * param.TileSize + PosX - (param.Width >> 1);
	var TileStY = ~~(((param.Height >> 1) - PosY + param.TileSize - 1) / param.TileSize);
	var OffsY   = TileStY * param.TileSize + PosY - (param.Height >> 1);
	var OffsX;
	
	TileStX = TileX - TileStX;
	TileY   = TileY - TileStY;
	
	var w, h, e;
	
	// 表示
	for(var y = 0; y < param.Height;){
		
		TileX = TileStX;
		OffsX = OffsStX;
		
		h = param.TileSize - OffsY;
		if(h > param.Height - y) h = param.Height - y;
		
		for(var x = 0; x < param.Width;){
			
			w = param.TileSize - OffsX;
			if(w > param.Width - x) w = param.Width - x;
			
			// Image 存在確認
			var key = TileX + "," + TileY;
			if(Vsd.IsSaving && param.MapImg[key].WaitAsyncLoadComplete(10000));
			
			if(param.MapImg[key].Status == HTTP_STATUS_COMPLETED){
				Vsd.PutImage(param.X + x, param.Y + y, param.MapImg[key], 0, OffsX, OffsY, w, h);
			}else{
				NoMap(param.X + x, param.Y + y, param.X + x + w - 1, param.Y + y + h - 1);
			}
			
			++TileX;
			OffsX = 0;
			x += w;
		}
		
		++TileY;
		OffsY = 0;
		y += h;
	}
	
	function FetchMapTile(frame, param){
		// タイル番号，タイル内 x,y 座標を求める
		var PosX = Lng2Tile(Log.Values.Longitude(frame), param.TileZoom); var TileX = ~~PosX;
		var PosY = Lat2Tile(Log.Values.Latitude( frame), param.TileZoom); var TileY = ~~PosY;
		PosX = ~~((PosX - TileX) * param.TileSize);
		PosY = ~~((PosY - TileY) * param.TileSize);
		
		//Print("X=" + TileX + ":" + PosX + " Y=" + TileY + ":" + PosY + "\n");
		
		// プリフェッチするタイル番号の範囲を求める
		var TileStX = ~~((PosX - (param.Width  >> 1) + 1 - param.TileSize) / param.TileSize);
		var TileEdX = ~~((PosX + (param.Width  >> 1) + 1) / param.TileSize);
		var TileStY = ~~((PosY - (param.Height >> 1) + 1 - param.TileSize) / param.TileSize);
		var TileEdY = ~~((PosY + (param.Height >> 1) + 1) / param.TileSize);
		
		// プリフェッチ
		var url;
		for(var x = TileX + TileStX; x <= TileX + TileEdX; ++x){
			for(var y = TileY + TileStY; y <= TileY + TileEdY; ++y){
				var key = x + "," + y;
				if(param.MapImg[key] === undefined){
					if(param.Maptype == "openstreetmap" || param.Maptype == "satellite"){
						url = param.GetUrl(x, y, param.TileZoom);
					}else{
						url = param.GMapURL + Tile2Lat(y + 0.5, param.TileZoom) + "," + Tile2Lng(x + 0.5, param.TileZoom);
					}
					param.MapImg[key] = new Image(url, HTTP_ASYNC);
					//Print("new " + key + "=" + url + "\n");
				}
			}
		}
	}
	
	// 走行軌跡
	if(param.PathColor != -1){
		Vsd.DrawMap(
			param.X, param.Y, param.X + param.Width - 1, param.Y + param.Height - 1,
			DRAW_LOADMAP, param.PathWidth, param.Zoom, param.PathColor
		);
	}
	
	// 自車インジケータ
	Vsd.DrawCarIndicator(
		param.X + param.Width  / 2,
		param.Y + param.Height / 2,
		Log.Direction, param.IndicatorSize, param.IndicatorColor
	);
	
	function Lng2Tile(lng, zoom){return (lng + 180) / 360 * Math.pow(2, zoom);}
	function Lat2Tile(lat, zoom){return (1 - Math.log(Math.tan(lat * Math.PI / 180) + 1 / Math.cos(lat * Math.PI / 180))/ Math.PI) / 2 * Math.pow(2, zoom);}
	
	function Tile2Lng(x, z){
		return x / Math.pow(2, z) * 360 - 180;
	}
	function Tile2Lat(y, z){
		var n = Math.PI - 2 * Math.PI * y / Math.pow(2, z);
		return 180 / Math.PI * Math.atan(0.5 * (Math.exp(n) - Math.exp(-n)));
	}
	
	function NoMap(x1, y1, x2, y2){
		Vsd.DrawRect(x1, y1, x2, y2, 0xC0C0C0, DRAW_FILL);
		Vsd.DrawRect(x1, y1, x2, y2, 0x808080);
		Vsd.DrawLine(x1, y1, x2, y2, 0x808080);
		Vsd.DrawLine(x2, y1, x1, y2, 0x808080);
	}
}

//*** メータ用目盛り描画 *****************************************************

Vsd.DrawRoundMeterScale = function(param){
	return Vsd.DrawRoundMeterScaleSub(
		param.X, param.Y, param.R,
		param.Line1Len, param.Line1Width, param.Line1Color, param.Line1Cnt,
		param.Line2Len, param.Line2Width, param.Line2Color, param.Line2Cnt,
		param.MinAngle, param.MaxAngle,
		param.MinVal, param.MaxVal,
		param.NumR, param.FontColor, param.Font
	);
}

Vsd.DrawLinearMeterScale = function(param){
	return Vsd.DrawLinearMeterScaleSub(
		param.Flag,
		param.X, param.Y, param.Width,
		param.Line1Len, param.Line1Width, param.Line1Color, param.Line1Cnt,
		param.Line2Len, param.Line2Width, param.Line2Color, param.Line2Cnt,
		param.MinVal, param.MaxVal,
		param.NumPos, param.FontColor, param.Font
	);
}

//////////////////////////////////////////////////////////////////////////////
// 衛星画像 + 走行軌跡

Vsd.DrawTrackMap = function(param){
	if(param === undefined || param === null) return;
	if(Log.Longitude === undefined || Log.Latitude === undefined) return;
	
	if(!(param.Flag & DRAW_SATELLITE)){
		Vsd.DrawMap(
			param.X1, param.Y1, param.X2, param.Y2,
			param.Flag,
			param.Width, param.R, param.ColorIndicator, param.Color0G, param.ColorPlus, param.ColorMinus
		);
		return;
	}
	
	var angleTenths = (Vsd.Config_map_angle !== undefined) ? Vsd.Config_map_angle : 0;
	var angleDeg = angleTenths / 10;

	var state = param._SatelliteMapState;
	if(state === undefined){
		state = param._SatelliteMapState = {
			initialized: false,
			x1: 0, y1: 0, x2: 0, y2: 0,
			viewW: 0, viewH: 0,
			mapX1: 0, mapY1: 0, mapX2: 0, mapY2: 0,
			mapSizeX: 0, mapSizeY: 0,
			zoom: 0,
			tileX: 0, tileY: 0, tileW: 0, tileH: 0,
			boxCenterTileX: 0, boxCenterTileY: 0,
			boxSpanTiles: 1,
			compCenterX: 0, compCenterY: 0,
			tiles: {},
			compositeImg: null,
			compositeW: 0, compositeH: 0,
			originLat: 0, originLon: 0,
			mpp: 1,
			cachedAngle: null,
			rotatedImg: null,
			cropReady: false,
			srcX: 0, srcY: 0, srcW: 0, srcH: 0,
			dstX: 0, dstY: 0
		};
	}

	// 1. 最終の衛星画像があり、角度変化がないなら真っ先に描画
	if(state.rotatedImg !== null && state.cachedAngle === angleTenths){
		Vsd.PutImage(state.dstX, state.dstY, state.rotatedImg, 0);
		drawTrackMap(
			state.mapX1, state.mapY1, state.mapX2, state.mapY2,
			param.Width, param.R, param.ColorIndicator, param.Color0G, param.ColorPlus, param.ColorMinus
		);
		return;
	}

	const TILE_SIZE = 256;

	// 初回のみジオメトリ・ログ範囲・ズーム・タイル計画を確定
	if(!state.initialized){
		var x1 = param.X1;
		var y1 = param.Y1;
		var x2 = param.X2;
		var y2 = param.Y2;

		var viewW = Math.max(1, x2 - x1 + 1);
		var viewH = Math.max(1, y2 - y1 + 1);
		var trackMargin = Math.round(Math.max(1, Math.round(Math.max(viewW, viewH) * 0.05)));
		var mapX1 = x1 + trackMargin;
		var mapY1 = y1 + trackMargin;
		var mapX2 = x2 - trackMargin;
		var mapY2 = y2 - trackMargin;
		var mapSizeX = Math.max(1, mapX2 - mapX1 + 1);
		var mapSizeY = Math.max(1, mapY2 - mapY1 + 1);

		var originLon = Log.Values.Longitude(0);
		var originLat = Log.Values.Latitude(0);
		var logMinLon = Log.Min.Longitude;
		var logMaxLon = Log.Max.Longitude;
		var logMinLat = Log.Min.Latitude;
		var logMaxLat = Log.Max.Latitude;

		var plan = calcSatelliteTilePlan(
			originLat, originLon,
			logMinLat, logMaxLat, logMinLon, logMaxLon,
			angleDeg * Math.PI / 180,
			mapSizeX, mapSizeY, TILE_SIZE
		);

		state.x1 = x1; state.y1 = y1; state.x2 = x2; state.y2 = y2;
		state.viewW = viewW; state.viewH = viewH;
		state.mapX1 = mapX1; state.mapY1 = mapY1; state.mapX2 = mapX2; state.mapY2 = mapY2;
		state.mapSizeX = mapSizeX; state.mapSizeY = mapSizeY;

		state.zoom = plan.zoom;
		state.tileX = plan.tileX;
		state.tileY = plan.tileY;
		state.tileW = plan.tileW;
		state.tileH = plan.tileH;
		state.boxCenterTileX = plan.boxCenterTileX;
		state.boxCenterTileY = plan.boxCenterTileY;
		state.boxSpanTiles = plan.boxSpanTiles;
		state.originLat = originLat;
		state.originLon = originLon;
		state.mpp = calcMetersPerPixel(originLat, plan.zoom, TILE_SIZE);
		state.initialized = true;

		requestTiles(state, TILE_SIZE, Vsd.IsSaving == 1);
	}

	// タイル取得完了チェック
	var allLoaded = state.compositeImg !== null || checkTilesReady(state, Vsd.IsSaving == 1);

	if(allLoaded){
		// 合成タイル画像（リサイズ・回転前）を保持・生成
		if(state.compositeImg === null){
			state.compositeImg = buildCompositeTileImage(state, TILE_SIZE);
			state.compositeW = state.compositeImg.Width;
			state.compositeH = state.compositeImg.Height;
			disposeTiles(state);
		}

		// Vsd.Config_map_angle が変化したときだけリサイズ・回転・クロップを再生成
		if(state.rotatedImg === null || state.cachedAngle !== angleTenths){
			var rotW = Math.max(1e-6, Log.Max.X - Log.Min.X);
			var rotH = Math.max(1e-6, Log.Max.Y - Log.Min.Y);
			var scaleLog = calcDrawMapScaleAndAlign(
				state.mapX1, state.mapY1, state.mapX2, state.mapY2,
				rotW, rotH, ALIGN_HCENTER | ALIGN_VCENTER
			);

			disposeImage(state.rotatedImg);
			state.rotatedImg = buildScaledAndRotatedImage(
				state, scaleLog, angleDeg
			);
			state.cachedAngle = angleTenths;

			if(state.rotatedImg !== null){
				state.srcX = 0;
				state.srcY = 0;
				state.srcW = state.rotatedImg.Width;
				state.srcH = state.rotatedImg.Height;
				// outImg を viewW x viewH 枠に揃えて生成しているため (x1, y1) にそのまま配置
				state.dstX = state.x1;
				state.dstY = state.y1;
				state.cropReady = true;
			}
		}

		if(state.rotatedImg !== null){
			Vsd.PutImage(state.dstX, state.dstY, state.rotatedImg, 0);
		}
	}

	// 走行軌跡を描画
	drawTrackMap(
		state.mapX1, state.mapY1, state.mapX2, state.mapY2,
		param.Width, param.R, param.ColorIndicator, param.Color0G, param.ColorPlus, param.ColorMinus
	);

	// --- ヘルパ関数群 ---

	function drawTrackMap(mx1, my1, mx2, my2, lineW, rad, cInd, c0, cPlus, cMinus){
		Vsd.DrawMap(
			mx1, my1, mx2, my2,
			ALIGN_HCENTER | ALIGN_VCENTER,
			lineW, rad, cInd, c0, cPlus, cMinus
		);
	}

	// CVsdFilterDraw.cpp の DrawMap と同じスケール・余白詰め計算
	function calcDrawMapScaleAndAlign(x1, y1, x2, y2, mapSizeX, mapSizeY, uFlag){
		var iWidth = x2 - x1 + 1;
		var iHeight = y2 - y1 + 1;
		var dScaleX = iWidth / mapSizeX;
		var dScaleY = iHeight / mapSizeY;
		var dScale;
		var alignedX1 = x1;
		var alignedY1 = y1;

		if(dScaleX < dScaleY){
			dScale = dScaleX;
			if(uFlag & ALIGN_VCENTER){
				alignedY1 = y1 + Math.floor((iHeight - Math.floor(mapSizeY * dScale)) / 2);
			}else if(uFlag & ALIGN_BOTTOM){
				alignedY1 = y1 + (iHeight - Math.floor(mapSizeY * dScale));
			}
		}else{
			dScale = dScaleY;
			if(uFlag & ALIGN_HCENTER){
				alignedX1 = x1 + Math.floor((iWidth - Math.floor(mapSizeX * dScale)) / 2);
			}else if(uFlag & ALIGN_RIGHT){
				alignedX1 = x1 + (iWidth - Math.floor(mapSizeX * dScale));
			}
		}

		return {
			scale: dScale,
			x1: alignedX1,
			y1: alignedY1,
			drawnW: mapSizeX * dScale,
			drawnH: mapSizeY * dScale
		};
	}

	function lng2Tile(lng, z){
		return (lng + 180) / 360 * Math.pow(2, z);
	}

	function lat2Tile(lat, z){
		var rad = lat * Math.PI / 180;
		return (1 - Math.log(Math.tan(rad) + 1 / Math.cos(rad)) / Math.PI) / 2 * Math.pow(2, z);
	}

	function calcMetersPerPixel(lat, z, tileSize){
		var worldTiles = Math.pow(2, z);
		var lngSpanDeg = 360 / worldTiles;
		var metersPerTile = GetDistanceByLngLat(0, lat, lngSpanDeg, lat);
		return metersPerTile / tileSize;
	}

	function rotatePointAround(px, py, cx, cy, angleDeg){
		var rad = angleDeg * Math.PI / 180;
		var cosT = Math.cos(rad);
		var sinT = Math.sin(rad);
		var dx = px - cx;
		var dy = py - cy;
		return {
			x: cx + dx * cosT - dy * sinT,
			y: cy + dx * sinT + dy * cosT
		};
	}

	function calcSatelliteTilePlan(
		originLat, originLon,
		minLat, maxLat, minLon, maxLon,
		thetaRad, rw, rh, tileSize
	){
		var cosT = Math.abs(Math.cos(thetaRad));
		var sinT = Math.abs(Math.sin(thetaRad));

		var x0 = lng2Tile(minLon, 18) * tileSize;
		var x1t = lng2Tile(maxLon, 18) * tileSize;
		var y0 = lat2Tile(maxLat, 18) * tileSize;
		var y1t = lat2Tile(minLat, 18) * tileSize;

		var w = Math.max(1, Math.abs(x1t - x0));
		var h = Math.max(1, Math.abs(y1t - y0));
		var rotW = w * cosT + h * sinT;
		var rotH = w * sinT + h * cosT;
		var scale18 = Math.min(rw / rotW, rh / rotH);

		var chosenZ = 18;
		if(scale18 <= 0 || !isFinite(scale18)){
			chosenZ = 14;
		}else if(scale18 > 1){
			// z=18 で既に scale > 1 の場合、これ以上上げられないので 18 のまま（必要なら上限クランプ）
			chosenZ = 18;
		}else{
			// scale(z) = scale18 / 2^(18 - z) <= 1 を満たす最大（＝最も精細）の z を狙う
			// 0.5 < scale <= 1 に寄せたいなら、scale18 <= 0.5 のとき z を下げる
			if(scale18 <= 0.5){
				var dz = Math.ceil(Math.log(0.5 / scale18) / Math.LN2);
				chosenZ = 18 - dz;
			}
		}

		// 5〜18 にクランプ
		if(chosenZ < 5) chosenZ = 5;
		if(chosenZ > 18) chosenZ = 18;
		
		var totalTiles = Math.pow(2, chosenZ);
		var maxTile = totalTiles - 1;

		var tMinX = lng2Tile(minLon, chosenZ);
		var tMaxX = lng2Tile(maxLon, chosenZ);
		var tMinY = lat2Tile(maxLat, chosenZ);
		var tMaxY = lat2Tile(minLat, chosenZ);

		var spanW = Math.max(1, Math.abs(tMaxX - tMinX));
		var spanH = Math.max(1, Math.abs(tMaxY - tMinY));

		var marginTiles = 2;
		var maxSpanTiles = 16;
		var diagTiles = Math.sqrt(spanW * spanW + spanH * spanH);
		var needTiles = Math.ceil(diagTiles) + marginTiles;

		var tileW = Math.min(totalTiles, Math.max(3, Math.min(maxSpanTiles, needTiles)));
		var tileH = tileW;

		var boxCenterX = (tMinX + tMaxX) / 2;
		var boxCenterY = (tMinY + tMaxY) / 2;

		var tileX = Math.floor(boxCenterX - tileW / 2);
		var tileY = Math.floor(boxCenterY - tileH / 2);

		if(tileX < 0) tileX = 0;
		if(tileY < 0) tileY = 0;
		if(tileX + tileW > totalTiles) tileX = Math.max(0, totalTiles - tileW);
		if(tileY + tileH > totalTiles) tileY = Math.max(0, totalTiles - tileH);

		if(tileX > maxTile) tileX = Math.max(0, maxTile - tileW + 1);
		if(tileY > maxTile) tileY = Math.max(0, maxTile - tileH + 1);

		return {
			zoom: chosenZ,
			tileX: tileX,
			tileY: tileY,
			tileW: tileW,
			tileH: tileH,
			boxCenterTileX: boxCenterX,
			boxCenterTileY: boxCenterY,
			boxSpanTiles: diagTiles + 1
		};
	}

	function getSatelliteTileUrl(x, y, z){
		return `https://cyberjapandata.gsi.go.jp/xyz/seamlessphoto/${z}/${x}/${y}.jpg`;
	}

	function requestTiles(st, tileSize, syncMode){
		var flags = syncMode ? 0 : HTTP_ASYNC;
		for(var dy = 0; dy < st.tileH; ++dy){
			for(var dx = 0; dx < st.tileW; ++dx){
				var tx = st.tileX + dx;
				var ty = st.tileY + dy;
				var key = tx + "," + ty;
				if(st.tiles[key] === undefined){
					st.tiles[key] = new Image(getSatelliteTileUrl(tx, ty, st.zoom), flags);
				}
			}
		}
	}

	function checkTilesReady(st, syncMode){
		for(var dy = 0; dy < st.tileH; ++dy){
			for(var dx = 0; dx < st.tileW; ++dx){
				var key = (st.tileX + dx) + "," + (st.tileY + dy);
				var img = st.tiles[key];
				if(img === undefined) return false;
				if(syncMode){
					img.WaitAsyncLoadComplete(10000);
				}
				if(img.Status != HTTP_STATUS_COMPLETED){
					return false;
				}
			}
		}
		return true;
	}

	function buildCompositeTileImage(st, tileSize){
		var rawW = st.tileW * tileSize;
		var rawH = st.tileH * tileSize;

		var centerPxX = (st.boxCenterTileX - st.tileX) * tileSize;
		var centerPxY = (st.boxCenterTileY - st.tileY) * tileSize;
		var halfNeed = Math.ceil((st.boxSpanTiles * tileSize) / 2);
		var minSide = Math.max(1, Math.min(Math.min(rawW, rawH), halfNeed * 2));

		var cropLeft = Math.floor(centerPxX - minSide / 2);
		var cropTop = Math.floor(centerPxY - minSide / 2);

		// 二重丸め回避のため、compositeImg 内の真の基準点端数を保持
		st.compCenterX = centerPxX - cropLeft;
		st.compCenterY = centerPxY - cropTop;

		var squareCanvas = new Image(minSide, minSide);

		for(var dy = 0; dy < st.tileH; ++dy){
			for(var dx = 0; dx < st.tileW; ++dx){
				var key = (st.tileX + dx) + "," + (st.tileY + dy);
				var tileImg = st.tiles[key];
				if(tileImg === undefined || tileImg.Status != HTTP_STATUS_COMPLETED){
					continue;
				}

				var tileLeft = dx * tileSize;
				var tileTop = dy * tileSize;
				var tileRight = tileLeft + tileSize;
				var tileBottom = tileTop + tileSize;

				var interLeft = Math.max(cropLeft, tileLeft);
				var interTop = Math.max(cropTop, tileTop);
				var interRight = Math.min(cropLeft + minSide, tileRight);
				var interBottom = Math.min(cropTop + minSide, tileBottom);

				if(interRight <= interLeft || interBottom <= interTop){
					continue;
				}

				var srcX = interLeft - tileLeft;
				var srcY = interTop - tileTop;
				var srcW = interRight - interLeft;
				var srcH = interBottom - interTop;
				var dstX = interLeft - cropLeft;
				var dstY = interTop - cropTop;

				squareCanvas.PutImage(dstX, dstY, tileImg, 0, srcX, srcY, srcW, srcH);
			}
		}

		return squareCanvas;
	}

	function buildScaledAndRotatedImage(st, scaleInfo, angleDeg){
		if(st.compositeImg === null) return null;
		if(st.compositeImg.Width <= 0 || st.compositeImg.Height <= 0) return null;

		var scaleLog = scaleInfo.scale;
		var tileScale = scaleLog * st.mpp;
		var scaledW = Math.max(1, Math.round(st.compositeW * tileScale));
		var scaledH = Math.max(1, Math.round(st.compositeH * tileScale));

		// 元キャッシュを壊さないよう複製してリサイズ・回転
		var rotImg = new Image(st.compositeImg);
		rotImg.Resize(scaledW, scaledH);

		var pivotX = scaledW / 2;
		var pivotY = scaledH / 2;
		rotImg.Rotate(pivotX, pivotY, angleDeg);

		// compositeImg 内の衛星画像基準点を回転後座標へ変換
		var compCx = st.compCenterX;
		var compCy = st.compCenterY;

		// 実際のリサイズ倍率を使用
		var actualScaleX = scaledW / st.compositeW;
		var actualScaleY = scaledH / st.compositeH;

		var refPt = rotatePointAround(
			compCx * actualScaleX,
			compCy * actualScaleY,
			pivotX,
			pivotY,
			angleDeg
		);

		//////////////////////////////////////////////////////////////////////
		// 衛星画像基準点を C++ の GPS ローカル座標へ変換
		//////////////////////////////////////////////////////////////////////

		// GPS 原点のタイル座標
		var originTileX = lng2Tile(st.originLon, st.zoom);
		var originTileY = lat2Tile(st.originLat, st.zoom);

		// X0：東方向が正
		// Y0：南方向が正
		var baseX =
			(st.boxCenterTileX - originTileX) * 256 * st.mpp;

		var baseY =
			(st.boxCenterTileY - originTileY) * 256 * st.mpp;

		// RotateMap と対応する回転
		var rad = angleDeg * Math.PI / 180;
		var cosT = Math.cos(rad);
		var sinT = Math.sin(rad);

		var gpsX = baseX * cosT - baseY * sinT;
		var gpsY = baseX * sinT + baseY * cosT;

		// DrawMap と同じスケール・オフセット
		var targetX =
			scaleInfo.x1 +
			(gpsX - Log.Min.X) * scaleLog;

		var targetY =
			scaleInfo.y1 +
			(gpsY - Log.Min.Y) * scaleLog;

		// outImg 内の目標座標
		var targetInOutX = targetX - st.x1;
		var targetInOutY = targetY - st.y1;

		//////////////////////////////////////////////////////////////////////
		// Crop
		//////////////////////////////////////////////////////////////////////

		var cropW = Math.max(1, st.viewW);
		var cropH = Math.max(1, st.viewH);

		var srcX = Math.round(refPt.x - targetInOutX);
		var srcY = Math.round(refPt.y - targetInOutY);

		var outImg = new Image(cropW, cropH);

		var interLeft = Math.max(0, srcX);
		var interTop = Math.max(0, srcY);
		var interRight = Math.min(rotImg.Width, srcX + cropW);
		var interBottom = Math.min(rotImg.Height, srcY + cropH);

		if(interRight > interLeft && interBottom > interTop){
			var copyW = interRight - interLeft;
			var copyH = interBottom - interTop;
			var copyDstX = interLeft - srcX;
			var copyDstY = interTop - srcY;

			outImg.PutImage(
				copyDstX, copyDstY,
				rotImg, 0,
				interLeft, interTop,
				copyW, copyH
			);
		}

		rotImg.Dispose();
		return outImg;
	}

	function disposeTiles(st){
		var keys = Object.keys(st.tiles);
		for(var i = 0; i < keys.length; ++i){
			disposeImage(st.tiles[keys[i]]);
		}
		st.tiles = {};
	}

	function disposeImage(img){
		if(img !== null && img !== undefined){
			img.Dispose();
		}
	}
};
