#pragma once

std::wstring MultiByteToWide(const char* szText, UINT codePage) ;
std::string WideToMultiByte(const wchar_t* wszText, UINT codePage) ;

// ANSI -> Wide
inline std::wstring AnsiToWide(const char* szText) { return MultiByteToWide(szText, CP_ACP); }
inline std::wstring AnsiToWide(const std::string& strText) { return AnsiToWide(strText.c_str()); }

// Wide -> ANSI
inline std::string WideToAnsi(const wchar_t* wszText) { return WideToMultiByte(wszText, CP_ACP); }
inline std::string WideToAnsi(const std::wstring& wstrText) { return WideToAnsi(wstrText.c_str()); }

// UTF-8 -> Wide
inline std::wstring Utf8ToWide(const char* u8szText) { return MultiByteToWide(u8szText, CP_UTF8); }
inline std::wstring Utf8ToWide(const std::string& u8strText) { return Utf8ToWide(u8strText.c_str()); }

// Wide -> UTF-8
inline std::string WideToUtf8(const wchar_t* wszText) { return WideToMultiByte(wszText, CP_UTF8); }
inline std::string WideToUtf8(const std::wstring& wstrText) { return WideToUtf8(wstrText.c_str()); }

// ANSI -> UTF-8
inline std::string AnsiToUtf8(const char* szText) { return WideToUtf8(AnsiToWide(szText)); }
inline std::string AnsiToUtf8(const std::string& strText) { return AnsiToUtf8(strText.c_str()); }

// UTF-8 -> ANSI
inline std::string Utf8ToAnsi(const char* u8szText) { return WideToAnsi(Utf8ToWide(u8szText)); }
inline std::string Utf8ToAnsi(const std::string& u8strText) { return Utf8ToAnsi(u8strText.c_str()); }

std::wstring GetModuleFileNameDirectString(HMODULE hModule = nullptr);

enum{
	STF_DRV		= 1 << 0,
	STF_PATH	= 1 << 1,
	STF_NODE	= 1 << 2,
	STF_EXT		= 1 << 3,
	STF_SHORT	= 1 << 4,
	STF_LONG	= 1 << 5,
	STF_FULL	= 1 << 6,
	
	STF_NAME	= STF_NODE | STF_EXT,
	STF_PATH2	= STF_DRV  | STF_PATH
};

std::wstring StrTokFile(const std::wstring& wstrFilename, UINT mode, const std::wstring& wstrCdir = L"");

inline std::string StrTokFile(const std::string& strFilename, UINT mode, const std::string& strCdir = ""){
	return WideToAnsi(
		StrTokFile(
			AnsiToWide(strFilename),
			mode,
			AnsiToWide(strCdir)
		)
	);
}

bool IsExt(const std::wstring& wstrFile, const std::wstring& wstrExt);

BOOL ListTree(
	std::wstring wstrBasePath,
	const std::wstring& wstrPattern,
	BOOL (*CallbackFunc)(const std::wstring&, const std::wstring&, void*),
	void* pParam
);

class CPushDir {
public:
	CPushDir(LPCWSTR wszPath) {
		int iBufSize = GetCurrentDirectory(0, nullptr);
		m_wstrCurDir.resize(iBufSize, '\0');
		GetCurrentDirectory(iBufSize, &m_wstrCurDir[0]);
		SetCurrentDirectory(wszPath);
	}

	~CPushDir() {
		SetCurrentDirectory(m_wstrCurDir.c_str());
	}

private:
	std::wstring m_wstrCurDir;
};
