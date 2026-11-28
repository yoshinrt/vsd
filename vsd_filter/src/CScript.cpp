/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CScript.cpp - JavaScript
	
*****************************************************************************/

#include "StdAfx.h"
#include "CVsdFilter.h"
#include "CScript.h"

/*** static メンバ（；´д⊂）***********************************************/

LPCSTR CScript::m_szErrorMsgID[] = {
	#define DEF_ERROR(id, msg)	msg,
	#include "def_error.h"
};

/*** コンストラクタ *********************************************************/

CScript::CScript(CVsdFilter *pVsd, bool bNoVsdObject) :
	m_pVsd(pVsd),
	m_pRuntime(pVsd->m_JsRuntime.get()),
	m_JsContext(pVsd->m_JsRuntime.get()),
	m_bNoVsdObject(bNoVsdObject) {
	DebugMsgD(":CScript::CScript():%X\n", GetCurrentThreadId());
	m_uError		= ERR_OK;
}

/*** デストラクタ ***********************************************************/

CScript::~CScript(){
	DebugMsgD(":CScript::~CScript():%X\n", GetCurrentThreadId());
}

/*** Exception メッセージ取得 ***********************************************/

std::string CScript::ReportException(const qjsb::JSException& e){
	std::string u8strMsg = e.what();
	u8strMsg += e.stack();
	return u8strMsg;
}

/*** Print ******************************************************************/

void CScript::Print(const std::string& u8strMsg){
	CVsdFilter::Print(Utf8ToWide(u8strMsg).c_str());
}

int CScript::MessageBox(
	const std::string& u8strMsg,
	const std::string& u8strCaption,
	UINT	uType
){
	return ::MessageBox(nullptr, Utf8ToWide(u8strMsg).c_str(),
		u8strCaption.empty() ? L"VSD filter JavaScript message" : Utf8ToWide(u8strCaption).c_str(),
		uType
	);
}

void CScript::DebugPrint(const std::string& u8strMsg){
	OutputDebugStringW(Utf8ToWide(u8strMsg).c_str());
}

/*** JavaScript interface のセットアップ ************************************/

UINT CScript::Initialize(){
	if (m_bInitialized) return ERR_OK;
	m_bInitialized = true;
	
	// グローバルオブジェクトの生成
	js_std_init_handlers(m_pRuntime);
	js_init_module_std(m_JsContext.get(), "std");
	js_init_module_os(m_JsContext.get(), "os");

	RegisterJsClass();
	
	// Vsd 公開
	if (!m_bNoVsdObject) {
		m_JsContext.setGlobal("Vsd", qjsb::pushBorrowed(m_JsContext, m_pVsd));
	}
	
	return RunScript(R"(
		import * as std from "std";
		import * as os from "os";
		globalThis.std = std;
		globalThis.os = os;
	)", true);
}

/*** スクリプトファイルの実行 ***********************************************/

UINT CScript::RunFile(LPCWSTR wszFileName){
	CPushDir push_dir(m_pVsd->m_wstrPluginDir.c_str());
	
	std::string u8strFileName = WideToUtf8(wszFileName);

	m_u8strErrorMsg.clear();

	if ((m_uError = Initialize()) != ERR_OK) {
		return m_uError;
	}

	std::ifstream ifs(wszFileName, std::ios::binary);
	if (!ifs) {
		m_u8strErrorMsg = std::format("Failed to open script file: {}", u8strFileName);
		return m_uError = ERR_CANT_OPEN_FILE;
	}

	std::vector<char> source((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
	if (source.empty()) {
		m_u8strErrorMsg = std::format("Script file is empty: {}", u8strFileName);
		return m_uError = ERR_SCRIPT;
	}

	source.push_back('\0');

	try {
		m_JsContext.eval(source.data(), u8strFileName);
	}
	catch (const qjsb::JSException& e) {
		m_u8strErrorMsg = ReportException(e);
		return m_uError = ERR_SCRIPT;
	}

	return m_uError = ERR_OK;
}

//////////////////////////////////////////////////////////////////////////////
// Script ダイレクト実行

UINT CScript::RunScript(LPCSTR u8szScript, bool bModule){
	try {
		bModule ? m_JsContext.evalModule(u8szScript) : m_JsContext.eval(u8szScript);
	}
	catch (const qjsb::JSException& e) {
		m_u8strErrorMsg = ReportException(e);
		return m_uError = ERR_SCRIPT;
	}

	return m_uError = ERR_OK;
}

/*** function 名指定実行 *********************************************************/

qjsb::Value CScript::CallRaw(
	const char* u8szName,
	int argc,
	JSValueConst* argv
) {
	m_u8strErrorMsg.clear();

	qjsb::Value func = m_JsContext.getGlobal(u8szName);

	if (!func.isFunction()) {
		m_u8strErrorMsg = std::string(u8szName) + " is not a function";
		m_uError = ERR_SCRIPT;
		return qjsb::Value(m_JsContext.get(), JS_UNDEFINED);
	}

	JSValue v = JS_Call(m_JsContext.get(), func.get(), JS_UNDEFINED, argc, argv);

	if (JS_IsException(v)) {
		JS_FreeValue(m_JsContext.get(), v);
		try{
			qjsb::throwJSException(m_JsContext.get());
		}
		catch (const qjsb::JSException& e) {
			m_u8strErrorMsg = ReportException(e);
			m_uError = ERR_SCRIPT;
			return qjsb::Value(m_JsContext.get(), JS_UNDEFINED);
		}
	}

	return qjsb::Value(m_JsContext.get(), v);
}

/*** ログリード by JavaScript **********************************************/

BOOL LogReaderCallback(const std::wstring& wstrPath, const std::wstring& wstrFile, void *pParam){
	if(!IsExt(wstrFile, L".js")) return true;
	
	CScript &Script = *(CScript *)pParam;
	
	std::wstring wstrFullPath(wstrPath);
	wstrFullPath += wstrFile;
	Script.RunFile(wstrFullPath.c_str());
	
	return Script.m_uError == ERR_OK;
}

UINT CScript::InitLogReader(void){
	m_uError = ERR_OK;

	do {
		if (RunFile(L"_system/InitLogReader.js") != ERR_OK) break;

		// スクリプトロード
		std::wstring wstrPath(m_pVsd->m_wstrPluginDir);
		wstrPath += WIDEN(LOG_READER_DIR);
		
		if (!ListTree(wstrPath, L"*", LogReaderCallback, this)) {
			m_uError = ERR_CANT_OPEN_FILE;
			break;
		}

		RunScript(R"(
			if (typeof globalThis["SortLogReaderInfo"] === 'function') {
				SortLogReaderInfo();
			}
		)");
	} while (0);

	if(m_uError != ERR_OK) {
		m_pVsd->DispErrorMessage(GetErrorMessage());
	}
	return m_uError;
}
