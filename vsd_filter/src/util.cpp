#include "StdAfx.h"
#include "util.h"

//////////////////////////////////////////////////////////////////////////////
// 文字コード変換

std::wstring MultiByteToWide(const char* szText, UINT codePage) {
	if (szText == nullptr || *szText == '\0') {
		return {};
	}

	const int size = MultiByteToWideChar(
		codePage, 0,
		szText, -1,
		nullptr, 0
	);

	if (size <= 0) {
		return {};
	}

std::wstring wstrResult(static_cast<size_t>(size), L'\0');

	MultiByteToWideChar(
		codePage, 0,
		szText, -1,
		wstrResult.data(), size
	);

	wstrResult.resize(static_cast<size_t>(size - 1));
	return wstrResult;
}

std::string WideToMultiByte(const wchar_t* wszText, UINT codePage) {
	if (wszText == nullptr || *wszText == L'\0') {
		return {};
	}

	const int size = WideCharToMultiByte(
		codePage, 0,
		wszText, -1,
		nullptr, 0,
		nullptr, nullptr
	);

	if (size <= 0) {
		return {};
	}

	std::string strResult(static_cast<size_t>(size), '\0');

	WideCharToMultiByte(
		codePage, 0,
		wszText, -1,
		strResult.data(), size,
		nullptr, nullptr
	);

	strResult.resize(static_cast<size_t>(size - 1));
	return strResult;
}

//////////////////////////////////////////////////////////////////////////////
// ファイル名操作

std::wstring GetModuleFileNameDirectString(HMODULE hModule) {
	std::wstring wstrPath(MAX_PATH, '\0');

	while (true) {
		DWORD copied = ::GetModuleFileName(
			hModule,
			wstrPath.data(), // C++17以降。C++11/14なら &wstrPath[0]
			static_cast<DWORD>(wstrPath.size())
		);

		if (copied == 0) {
			throw std::runtime_error("GetModuleFileNameA failed. Error: " + std::to_string(::GetLastError()));
		}

		// バッファ内に収まった（copied は終端 '\0' を含まない文字数）
		if (copied < wstrPath.size()) {
			wstrPath.resize(copied);
			return wstrPath;
		}

		// copied == path.size() の場合はバッファ不足の可能性が高いため拡張して再試行
		if (::GetLastError() == ERROR_INSUFFICIENT_BUFFER || copied == wstrPath.size()) {
			wstrPath.resize(wstrPath.size() * 2);
			continue;
		}

		throw std::runtime_error("Unexpected error in GetModuleFileNameA. Error: " + std::to_string(::GetLastError()));
	}
}

namespace {

// GetFullPathNameW をバッファ拡張対応で呼び出すヘルパー
std::wstring ResolveFullPathW(const std::wstring& wstrTarget) {
	if (wstrTarget.empty()) {
		return L"";
	}

	DWORD needed = ::GetFullPathNameW(wstrTarget.c_str(), 0, nullptr, nullptr);
	if (needed == 0) {
		return wstrTarget; // 失敗時は元の文字列をフォールバック
	}

	std::wstring wstrBuf(needed, L'\0');
	DWORD written = ::GetFullPathNameW(wstrTarget.c_str(), needed, wstrBuf.data(), nullptr);
	if (written == 0) {
		return wstrTarget;
	}

	// written は終端 L'\0' を含まない文字数
	if (written < wstrBuf.size()) {
		wstrBuf.resize(written);
	} else {
		// 途中でパス長が変わった場合などの念のため再試行
		while (written >= wstrBuf.size()) {
			wstrBuf.resize(wstrBuf.size() * 2);
			written = ::GetFullPathNameW(
				wstrTarget.c_str(),
				static_cast<DWORD>(wstrBuf.size()),
				wstrBuf.data(),
				nullptr
			);
			if (written == 0) {
				return wstrTarget;
			}
		}
		wstrBuf.resize(written);
	}

	return wstrBuf;
}

// filename を cdir 基準で解決する（カレントディレクトリを汚さないスレッド安全な方式）
std::wstring MakeFullPathWithBase(const std::wstring& wstrFilename, const std::wstring& wstrCdir) {
	if (wstrCdir.empty()) {
		return ResolveFullPathW(wstrFilename);
	}

	// filename がすでにドライブ指定やルート/UNCパスなら cdir を基準にしない
	bool hasDrive = (wstrFilename.size() >= 2 && wstrFilename[1] == L':');
	bool isRootedOrUnc = (!wstrFilename.empty() && (wstrFilename[0] == L'\\' || wstrFilename[0] == L'/'));

	if (hasDrive || isRootedOrUnc) {
		return ResolveFullPathW(wstrFilename);
	}

	std::wstring combined = wstrCdir;
	if (!combined.empty() && combined.back() != L'\\' && combined.back() != L'/') {
		combined.push_back(L'\\');
	}
	combined += wstrFilename;

	return ResolveFullPathW(combined);
}

} // namespace

std::wstring StrTokFile(const std::wstring& wstrFilename, UINT mode, const std::wstring& wstrCdir) {
	std::wstring wstrSource = wstrFilename;

	if (mode & STF_FULL) {
		wstrSource = MakeFullPathWithBase(wstrSource, wstrCdir);
	}

	if (wstrSource.empty()) {
		return L"";
	}

	// 1. ドライブ部分（例: "C:"）
	size_t drvEnd = 0;
	if (wstrSource.size() >= 2 && wstrSource[1] == L':') {
		drvEnd = 2;
	}

	// 2. パス部分（ドライブの後ろから最後の '\\' の直後まで）
	size_t lastSlash = wstrSource.find_last_of(L'\\');
	size_t pathStart = drvEnd;
	size_t pathEnd = (lastSlash != std::wstring::npos && lastSlash >= drvEnd)
		? (lastSlash + 1)
		: drvEnd;

	// 3. ノード名（パス部分の後ろから最後の '.' の直前まで）
	size_t nodeStart = pathEnd;
	size_t lastDot = wstrSource.find_last_of(L'.');
	size_t extStart = (lastDot != std::wstring::npos && lastDot >= nodeStart)
		? lastDot
		: wstrSource.size();

	const UINT partMask = STF_DRV | STF_PATH | STF_NODE | STF_EXT;

	// パーツ指定フラグがひとつもない場合は全体を返す（元コードの _tcscpy(pDst, pSce) 相当）
	if ((mode & partMask) == 0) {
		return wstrSource;
	}

	std::wstring wstrResult;
	wstrResult.reserve(wstrSource.size());

	if (mode & STF_DRV) {
		wstrResult.append(wstrSource, 0, drvEnd);
	}
	if (mode & STF_PATH) {
		wstrResult.append(wstrSource, pathStart, pathEnd - pathStart);
	}
	if (mode & STF_NODE) {
		wstrResult.append(wstrSource, nodeStart, extStart - nodeStart);
	}
	if (mode & STF_EXT) {
		wstrResult.append(wstrSource, extStart, wstrSource.size() - extStart);
	}

	return wstrResult;
}

namespace {
constexpr wchar_t ascii_to_lower(wchar_t c) noexcept {
	return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c + (L'a' - L'A')) : c;
}

void to_lower_ascii_inplace(std::wstring& wstrText) noexcept {
	std::ranges::transform(wstrText, wstrText.begin(), ascii_to_lower);
}
}

bool IsExt(const std::wstring& wstrFile, const std::wstring& wstrExt){
	auto wstrFileExt = StrTokFile(wstrFile, STF_EXT);
	to_lower_ascii_inplace(wstrFileExt);
	return wstrFileExt == wstrExt;
}

//////////////////////////////////////////////////////////////////////////////
// ファイルリスト取得

// szBasePath: 探索開始ディレクトリ（関数内で末尾に '\' を付与して正規化します）
// szPattern : 検索パターン（例: "*", "*.txt"）
// CallbackFunc(現在のディレクトリパス(末尾 '\' 付き), ファイル名, pParam)
//   戻り値が false の場合は探索を中断します

BOOL ListTree(
	std::wstring wstrBasePath,
	const std::wstring& wstrPattern,
	BOOL (*CallbackFunc)(const std::wstring&, const std::wstring&, void*),
	void* pParam)
{
	// szBasePath が '\' で終わっていない場合の対処
	if (!wstrBasePath.empty() && wstrBasePath.back() != '\\') {
		wstrBasePath.push_back('\\');
	}

	const std::wstring wstrSearchPath = wstrBasePath + wstrPattern;

	WIN32_FIND_DATA FindData{};
	const HANDLE hFindFile = FindFirstFile(wstrSearchPath.c_str(), &FindData);

	BOOL bSuccess = TRUE;

	if (hFindFile != INVALID_HANDLE_VALUE) {
		do {
			const wchar_t* wszFileName = FindData.cFileName;

			// '_' で始まる名前、"."、".." を除外
			if (wszFileName[0] != L'_' &&
				wcscmp(wszFileName, L".") != 0 &&
				wcscmp(wszFileName, L"..") != 0) {

				if (FindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
					std::wstring wstrSubDir = wstrBasePath + wszFileName;
					if (!ListTree(std::move(wstrSubDir), wstrPattern, CallbackFunc, pParam)) {
						bSuccess = FALSE;
						break;
					}
				} else {
					if (CallbackFunc && !CallbackFunc(wstrBasePath, wszFileName, pParam)) {
						bSuccess = FALSE;
						break;
					}
				}
			}
		} while (FindNextFile(hFindFile, &FindData));

		FindClose(hFindFile);
	}

	return bSuccess;
}

