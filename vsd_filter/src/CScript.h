/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CScript.h - JavaScript
	
*****************************************************************************/

#pragma once

#include "CVsdLog.h"
#include "util.h"
#include "error_code.h"

/*** エラー *****************************************************************/

template<typename T>
[[noreturn]] void ThrowJsError(T msg);

template<typename T>
[[noreturn]] inline void JsRangeError(T msg){ThrowJsError(msg);}
template<typename T>
[[noreturn]] inline void JsReferenceError(T msg){ThrowJsError(msg);}
template<typename T>
[[noreturn]] inline void JsSyntaxError(T msg){ThrowJsError(msg);}
template<typename T>
[[noreturn]] inline void JsTypeError(T msg){ThrowJsError(msg);}
template<typename T>
[[noreturn]] inline void JsError(T msg){ThrowJsError(msg);}
[[noreturn]] inline void JsErrorNumOfArg(){JsSyntaxError(ERR_NUM_OF_ARG);}

/****************************************************************************/

class CVsdFilter;

class CScript {
  public:
	CScript(CVsdFilter* pVsd, bool bNoVsdObject = false);
	~CScript(void);
	
	void RegisterJsClass();
	UINT Initialize();
	UINT RunFile(LPCWSTR wszFileName);
	UINT RunScript(LPCSTR u8szScript, bool bModule = false);

	template<typename Ret, typename... Args>
	Ret Call(const char* u8szName, Args&&... args){
		std::array<qjsb::Value, sizeof...(Args)> jsArgs = {
			qjsb::Value(
				m_JsContext.get(),
				qjsb::to_js(
					m_JsContext.get(),
					std::forward<Args>(args)
				)
			)...
		};

		std::array<JSValueConst, sizeof...(Args)> argv{};

		for (size_t i = 0; i < jsArgs.size(); ++i) {
			argv[i] = jsArgs[i].get();
		}


		qjsb::Value result = CallRaw(
			u8szName,
			static_cast<int>(argv.size()),
			argv.empty() ? nullptr : argv.data()
		);

		if constexpr (!std::is_void_v<Ret>) {
			return qjsb::from_js<Ret>(
				m_JsContext.get(),
				result.get()
			);
		}
	}

	static std::string ReportException(const qjsb::JSException& e);
	
	LPCSTR GetErrorMessage(void){
		return m_u8strErrorMsg.empty() ? m_szErrorMsgID[m_uError] : m_u8strErrorMsg.c_str();
	}
	
	UINT InitLogReader(void);
	
	// Global オブジェクト
	static void DebugPrint(const std::string& u8strMsg);	// !js_global
	static int MessageBox(	// !js_global
		const std::string& u8strMsg,
		const std::string& u8strCaption,	// !default:""
		UINT	uType		// !default:MB_OK
	);
	
	static void Print(const std::string& u8strMsg);	// !js_global
	
	std::string Sprintf(int argc, JSValueConst* argv);
	/* !js_bind
		.method("Sprintf", [](JSContext* ctx, CScript* self, int argc, JSValueConst* argv) -> JSValue {
			return qjsb::to_js(ctx, self->Sprintf(argc, argv));
		})
	*/
	
	void Include(const std::string& u8strFileName){	// !js_func
		RunFile(Utf8ToWide(u8strFileName).c_str());
	}

	// 距離取得
	static double GetDistanceByLngLat(	// !js_global
		double dLong0, double dLati0,
		double dLong1, double dLati1
	){
		return CVsdLog::GPSLogGetLength(dLong0, dLati0, dLong1, dLati1);
	}
	
	// msg であればスルーパス，ERR_ID であればメッセージを返す
	static const char *ErrMsgOrID(const char *szMsg){return szMsg;}
	static const char *ErrMsgOrID(UINT uID){return m_szErrorMsgID[uID];}
	
	qjsb::Context& GetContext(void) { return m_JsContext; }
	JSContext* GetContextRaw(void) { return m_JsContext.get(); }

	UINT m_uError;
	
  private:
	static LPCSTR m_szErrorMsgID[];
	std::string m_u8strErrorMsg;
	bool m_bInitialized = false;
	
	CVsdFilter *m_pVsd;
	qjsb::Runtime m_JsRuntime;
	qjsb::Context m_JsContext;

	bool m_bNoVsdObject = false;

	qjsb::Value CallRaw(
		const char* u8szName,
		int argc,
		JSValueConst* argv
	);
};

template<typename T>
[[noreturn]] inline void ThrowJsError(T msg){
	throw std::runtime_error(CScript::ErrMsgOrID(msg));
}
