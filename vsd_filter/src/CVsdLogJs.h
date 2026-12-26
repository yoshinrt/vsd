/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CVsdLogJs.h - Vsd + GPS log manager for Javascript Log object
	
*****************************************************************************/

#pragma once
#include "CVsdLog.h"

class CVsdFilter;
class CVsdLogJs {
public:
	CVsdLogJs(CVsdFilter *pVsd);

private:
	enum {
		PROP_VAL,
		PROP_MAX,
		PROP_MIN,
	};

	CVsdFilter *m_pVsd;
	std::vector<CLog*> m_Logs;

	// CLog 取得
	CLog* GetLog(size_t idx) {
		if (idx >= m_Logs.size()) {
			return nullptr;
		}
		return m_Logs[idx];
	}

	static CVsdLogJs* GetSelf(JSContext* ctx, JSValueConst valSelf);
	static JSValue logPropGetter(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv, int magic, JSValue* func_data);
	static JSValue fnValues(JSContext* ctx, JSValueConst this_val, int argc, JSValueConst* argv, int magic, JSValue* func_data);
};
