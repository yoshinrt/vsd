#ifndef DEF_LOG_T
	#define DEF_LOG_T(name, type)	DEF_LOG(name)
#endif

DEF_LOG_T(Time,			CLogTime)
DEF_LOG(Speed)
DEF_LOG_T(Tacho,		CLogUShort)
DEF_LOG_T(Distance,		CLogUIntQ10)
DEF_LOG_T(Direction,	CLogDirection)
DEF_LOG_T(Longitude,	CLogIntQ23)
DEF_LOG_T(Latitude,		CLogIntQ23)
DEF_LOG(X)
DEF_LOG(Y)
DEF_LOG_T(Gx,			CLogShortQ12)
DEF_LOG_T(Gy,			CLogShortQ12)

#undef DEF_LOG
#undef DEF_LOG_T
