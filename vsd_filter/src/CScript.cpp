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
	m_JsContext(m_JsRuntime.get()),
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

//////////////////////////////////////////////////////////////////////////////
// sprintf

namespace {

template <typename... Args>
void append_formatted_part(std::string& out, const char* spec, Args... args) {
	int needed = std::snprintf(nullptr, 0, spec, args...);
	if (needed < 0) {
		JsError("snprintf failed in sprintf");
	}
	const size_t old_size = out.size();
	out.resize(old_size + static_cast<size_t>(needed) + 1);
	int written = std::snprintf(out.data() + old_size,
								static_cast<size_t>(needed) + 1,
								spec, args...);
	if (written < 0) {
		out.resize(old_size);
		JsError("snprintf failed in sprintf");
	}
	out.resize(old_size + static_cast<size_t>(needed));
}

bool is_flag_char(char c) noexcept {
	return c == '-' || c == '+' || c == ' ' || c == '#' || c == '0';
}

bool is_digit_char(char c) noexcept {
	return c >= '0' && c <= '9';
}

} // namespace

std::string CScript::Sprintf(int argc, JSValueConst* argv) {
	if (argc < 1) {
		JsError("sprintf requires at least 1 argument (format)");
	}

	JSContext* ctx = GetContextRaw();
	std::string fmt = qjsb::from_js<std::string>(ctx, argv[0]);
	std::string result;
	result.reserve(fmt.size() * 2 + 32);

	int arg_idx = 1;
	size_t i = 0;
	const size_t n = fmt.size();

	while (i < n) {
		if (fmt[i] != '%') {
			result.push_back(fmt[i++]);
			continue;
		}

		if (i + 1 < n && fmt[i + 1] == '%') {
			result.push_back('%');
			i += 2;
			continue;
		}

		const size_t spec_start = i;
		++i; // '%'

		while (i < n && is_flag_char(fmt[i])) {
			++i;
		}

		int width = 0;
		bool has_width_star = false;
		if (i < n && fmt[i] == '*') {
			has_width_star = true;
			++i;
		} else {
			while (i < n && is_digit_char(fmt[i])) {
				++i;
			}
		}

		bool has_prec_star = false;
		if (i < n && fmt[i] == '.') {
			++i;
			if (i < n && fmt[i] == '*') {
				has_prec_star = true;
				++i;
			} else {
				while (i < n && is_digit_char(fmt[i])) {
					++i;
				}
			}
		}

		std::string length_mod;
		if (i < n && (fmt[i] == 'h' || fmt[i] == 'l')) {
			char c = fmt[i++];
			length_mod.push_back(c);
			if (i < n && fmt[i] == c) {
				length_mod.push_back(fmt[i++]);
			}
		} else if (i < n && (fmt[i] == 'j' || fmt[i] == 'z' || fmt[i] == 't' || fmt[i] == 'L')) {
			length_mod.push_back(fmt[i++]);
		}

		if (i >= n) {
			JsError("Incomplete format specifier in sprintf");
		}

		const char conv = fmt[i++];
		std::string spec;
		if (!has_width_star && !has_prec_star) {
			spec.assign(fmt.data() + spec_start, i - spec_start);
		} else {
			spec.push_back('%');
			for (size_t p = spec_start + 1; p < i; ++p) {
				if (fmt[p] != '*') spec.push_back(fmt[p]);
			}
		}

		if (has_width_star) {
			if (arg_idx >= argc) {
				JsError("Not enough arguments for '*' width in sprintf");
			}
			width = qjsb::from_js<int>(ctx, argv[arg_idx++]);
		}

		int prec = 0;
		if (has_prec_star) {
			if (arg_idx >= argc) {
				JsError("Not enough arguments for '*' precision in sprintf");
			}
			prec = qjsb::from_js<int>(ctx, argv[arg_idx++]);
		}

		if (arg_idx >= argc) {
			JsError("Not enough arguments for format specifier in sprintf");
		}

		JSValueConst val = argv[arg_idx++];

		switch (conv) {
		case 'd':
		case 'i': {
			if (length_mod == "ll" || length_mod == "j" || length_mod == "z" || length_mod == "t") {
				int64_t v = qjsb::from_js<int64_t>(ctx, val);
				if (has_width_star && has_prec_star)
					append_formatted_part(result, spec.c_str(), width, prec, v);
				else if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, v);
				else if (has_prec_star)
					append_formatted_part(result, spec.c_str(), prec, v);
				else
					append_formatted_part(result, spec.c_str(), v);
			} else {
				int32_t v = qjsb::from_js<int32_t>(ctx, val);
				if (has_width_star && has_prec_star)
					append_formatted_part(result, spec.c_str(), width, prec, v);
				else if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, v);
				else if (has_prec_star)
					append_formatted_part(result, spec.c_str(), prec, v);
				else
					append_formatted_part(result, spec.c_str(), v);
			}
			break;
		}
		case 'u':
		case 'o':
		case 'x':
		case 'X': {
			if (length_mod == "ll" || length_mod == "j" || length_mod == "z" || length_mod == "t") {
				uint64_t v = qjsb::from_js<uint64_t>(ctx, val);
				if (has_width_star && has_prec_star)
					append_formatted_part(result, spec.c_str(), width, prec, v);
				else if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, v);
				else if (has_prec_star)
					append_formatted_part(result, spec.c_str(), prec, v);
				else
					append_formatted_part(result, spec.c_str(), v);
			} else {
				uint32_t v = qjsb::from_js<uint32_t>(ctx, val);
				if (has_width_star && has_prec_star)
					append_formatted_part(result, spec.c_str(), width, prec, v);
				else if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, v);
				else if (has_prec_star)
					append_formatted_part(result, spec.c_str(), prec, v);
				else
					append_formatted_part(result, spec.c_str(), v);
			}
			break;
		}
		case 'f':
		case 'F':
		case 'e':
		case 'E':
		case 'g':
		case 'G':
		case 'a':
		case 'A': {
			double v = qjsb::from_js<double>(ctx, val);
			if (has_width_star && has_prec_star)
				append_formatted_part(result, spec.c_str(), width, prec, v);
			else if (has_width_star)
				append_formatted_part(result, spec.c_str(), width, v);
			else if (has_prec_star)
				append_formatted_part(result, spec.c_str(), prec, v);
			else
				append_formatted_part(result, spec.c_str(), v);
			break;
		}
		case 'c': {
			if (JS_IsString(val)) {
				std::string s = qjsb::from_js<std::string>(ctx, val);
				int ch = s.empty() ? 0 : static_cast<unsigned char>(s[0]);
				if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, ch);
				else
					append_formatted_part(result, spec.c_str(), ch);
			} else {
				int ch = qjsb::from_js<int>(ctx, val);
				if (has_width_star)
					append_formatted_part(result, spec.c_str(), width, ch);
				else
					append_formatted_part(result, spec.c_str(), ch);
			}
			break;
		}
		case 's': {
			std::string s = qjsb::from_js<std::string>(ctx, val);
			if (has_width_star && has_prec_star)
				append_formatted_part(result, spec.c_str(), width, prec, s.c_str());
			else if (has_width_star)
				append_formatted_part(result, spec.c_str(), width, s.c_str());
			else if (has_prec_star)
				append_formatted_part(result, spec.c_str(), prec, s.c_str());
			else
				append_formatted_part(result, spec.c_str(), s.c_str());
			break;
		}
		default: {
			std::string msg = std::string("Unsupported format specifier: %") + conv;
			JsError(msg.c_str());
		}
		}
	}

	return result;
}

/*** JavaScript interface のセットアップ ************************************/

UINT CScript::Initialize(){
	if (m_bInitialized) return ERR_OK;
	m_bInitialized = true;
	
	RegisterJsClass();
	
	// Vsd 公開
	if (!m_bNoVsdObject) {
		GetContext().setGlobal("Vsd", qjsb::pushBorrowed(GetContext(), m_pVsd));
	}

	// CScript 公開
	GetContext().setGlobal("VsdScript", qjsb::pushBorrowed(GetContext(), this));

	return RunScript(R"(
		function Include(file){VsdScript.Include(file);}
		function Sprintf(...arg){return VsdScript.Sprintf(...arg);}
		function Printf(...arg){Print(Sprintf(...arg));}
		for(const cls of [Image, Font, File, HttpClient]){
			cls.prototype[Symbol.dispose] = cls.prototype.Dispose;
		}
	)");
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
		GetContext().eval(source.data(), u8strFileName);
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
		bModule ? GetContext().evalModule(u8szScript) : GetContext().eval(u8szScript);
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

	qjsb::Value func = GetContext().getGlobal(u8szName);

	if (!func.isFunction()) {
		m_u8strErrorMsg = std::string(u8szName) + " is not a function";
		m_uError = ERR_SCRIPT;
		return qjsb::Value(GetContextRaw(), JS_UNDEFINED);
	}

	JSValue v = JS_Call(GetContextRaw(), func.get(), JS_UNDEFINED, argc, argv);

	if (JS_IsException(v)) {
		JS_FreeValue(GetContextRaw(), v);
		try{
			qjsb::throwJSException(GetContextRaw());
		}
		catch (const qjsb::JSException& e) {
			m_u8strErrorMsg = ReportException(e);
			m_uError = ERR_SCRIPT;
			return qjsb::Value(GetContextRaw(), JS_UNDEFINED);
		}
	}

	return qjsb::Value(GetContextRaw(), v);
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
