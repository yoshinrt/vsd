/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CHttpClient.cpp - WinHTTP client (sync / async)
	
*****************************************************************************/

#include "StdAfx.h"

#include "CHttpClient.h"
#include "util.h"
#include "error_code.h"

/*** 定数 *******************************************************************/

static constexpr int   HTTP_RESOLVE_TIMEOUT_MS = 5000;
static constexpr int   HTTP_CONNECT_TIMEOUT_MS = 10000;
static constexpr int   HTTP_SEND_TIMEOUT_MS    = 10000;
static constexpr int   HTTP_RECEIVE_TIMEOUT_MS = 15000;
static constexpr DWORD HTTP_MAX_RESERVE_BYTES  = 32 * 1024 * 1024;

/*** コンストラクタ・デストラクタ *******************************************/

CHttpClient::CHttpClient(){
}

CHttpClient::~CHttpClient(){
	Dispose();
}

void CHttpClient::Dispose(){
	std::shared_ptr<std::atomic<bool>> cancelToken;
	std::thread threadToJoin;

	{
		std::lock_guard<std::mutex> lock(m_Mutex);
		m_uAsyncGen.fetch_add(1, std::memory_order_acq_rel);
		cancelToken = m_AsyncCancel;
		if(cancelToken){
			cancelToken->store(true, std::memory_order_release);
		}
		if(m_bLoading){
			m_eStatus.store(Cancelled, std::memory_order_release);
		}
		threadToJoin = std::move(m_Thread);
	}

	if(threadToJoin.joinable()){
		threadToJoin.join();
	}

	{
		std::unique_lock<std::mutex> lock(m_Mutex);
		m_CondVar.wait(lock, [this] { return !m_bLoading; });
	}

	// Clear buffered data after thread has stopped
	m_vecData.clear();
	m_vecData.shrink_to_fit();
	m_iHttpStatus.store(0, std::memory_order_release);
}

/*** ステータス / 結果取得 **************************************************/

int CHttpClient::GetHttpStatus() const {
	if(m_eStatus.load(std::memory_order_acquire) == Loading){
		return 0;
	}
	return m_iHttpStatus.load(std::memory_order_acquire);
}

UINT CHttpClient::GetError() const {
	return static_cast<UINT>(m_uError.load(std::memory_order_acquire));
}

std::string CHttpClient::GetText() const {
	const UINT st = m_eStatus.load(std::memory_order_acquire);
	if(st == Loading || m_vecData.empty()){
		return std::string();
	}
	return std::string(reinterpret_cast<const char*>(m_vecData.data()), m_vecData.size());
}

std::vector<uint8_t> CHttpClient::GetData() const {
	const UINT st = m_eStatus.load(std::memory_order_acquire);
	if(st == Loading || m_vecData.empty()){
		return {};
	}
	return m_vecData;
}

UINT CHttpClient::WaitAsyncComplete(){
	std::unique_lock<std::mutex> lock(m_Mutex);
	m_CondVar.wait(lock, [this]{ return !m_bLoading; });
	return m_eStatus.load(std::memory_order_acquire);
}

/*** Request *******************************************************************/

UINT CHttpClient::Request(const std::string& strUrl, UINT mode){
	return Request(Utf8ToWide(strUrl).c_str(), mode);
}

UINT CHttpClient::Request(LPCWSTR wszUrl, UINT mode){
	return RequestInternal(wszUrl, mode, CompleteCallback{});
}

UINT CHttpClient::RequestAsync(LPCWSTR wszUrl, CompleteCallback onComplete){
	return RequestInternal(wszUrl, Async, std::move(onComplete));
}

UINT CHttpClient::RequestInternal(LPCWSTR wszUrl, UINT mode, CompleteCallback onComplete){
	DebugMsgD(">>HttpRequest:%016X\n", this);
	
	if(!wszUrl || wszUrl[0] == L'\0'){
		m_uError.store(ERROR_INVALID_PARAMETER, std::memory_order_release);
		m_iHttpStatus.store(0, std::memory_order_release);
		m_eStatus.store(Failed, std::memory_order_release);
		if(onComplete) onComplete(Failed);
		return ERR_WININET;
	}

	std::thread oldThread;
	std::shared_ptr<std::atomic<bool>> cancelToken;
	uint64_t gen = 0;

	{
		std::lock_guard<std::mutex> lock(m_Mutex);

		// 非同期実行中の Request は単に fail させる
		if(m_bLoading){
			return ERR_WININET;
		}

		// 前回の完了済みスレッドハンドルがあれば回収する
		if(m_Thread.joinable()){
			oldThread = std::move(m_Thread);
		}

		m_vecData.clear();
		m_iHttpStatus.store(0, std::memory_order_release);
		m_uError.store(ERROR_SUCCESS, std::memory_order_release);
		cancelToken = std::make_shared<std::atomic<bool>>(false);
		m_AsyncCancel = cancelToken;
		gen = m_uAsyncGen.fetch_add(1, std::memory_order_acq_rel) + 1;
		m_bLoading = true;
		m_eStatus.store(Loading, std::memory_order_release);
	}

	if(oldThread.joinable()){
		oldThread.join();
	}

	auto finish = [this, gen, cancelToken](UINT result){
		UINT finalStatus = Failed;
		{
			std::lock_guard<std::mutex> lock(m_Mutex);
			if(gen == m_uAsyncGen.load(std::memory_order_acquire)){
				if(cancelToken->load(std::memory_order_acquire)){
					finalStatus = Cancelled;
				}else if(result != ERR_OK){
					finalStatus = Failed;
				}else{
					finalStatus = Completed;
				}
				m_eStatus.store(finalStatus, std::memory_order_release);
			}else{
				finalStatus = m_eStatus.load(std::memory_order_acquire);
			}
			m_bLoading = false;
		}
		m_CondVar.notify_all();
		return finalStatus;
	};

	if(mode == Async){
		std::wstring wstrUrl(wszUrl);
		std::lock_guard<std::mutex> lock(m_Mutex);
		m_Thread = std::thread([this, url = std::move(wstrUrl), gen, cancelToken, finish, cb = std::move(onComplete)]() mutable {
			UINT result = ERR_OK;
			if(!cancelToken->load(std::memory_order_acquire)){
				result = ExecuteSync(url, gen, cancelToken);
			}
			const UINT finalStatus = finish(result);
			if(cb) cb(finalStatus);
		});
		DebugMsgD("<<HttpRequest:%016X:OK\n", this);
		return ERR_OK;
	}

	// 同期モード
	const UINT result = ExecuteSync(wszUrl, gen, cancelToken);
	const UINT finalStatus = finish(result);
	if(onComplete) onComplete(finalStatus);
	DebugMsgD("<<HttpRequest:%016X:%d\n", this, result);
	return result;
}

/*** WinHTTP 同期実行本体 ***************************************************/

UINT CHttpClient::ExecuteSync(
	const std::wstring& wstrUrl,
	uint64_t gen,
	const std::shared_ptr<std::atomic<bool>>& cancelToken
){
	UINT      result   = ERR_OK;
	HINTERNET hSession = nullptr;
	HINTERNET hConnect = nullptr;
	HINTERNET hRequest = nullptr;

	#ifdef DEBUG
		UINT uStartTime = GetTickCount();
	#endif

	do{
		// URL の分解
		URL_COMPONENTS urlComp{};
		WCHAR          wszHost[256]{};
		WCHAR          wszPath[2048]{};

		urlComp.dwStructSize     = sizeof(urlComp);
		urlComp.lpszHostName     = wszHost;
		urlComp.dwHostNameLength = _countof(wszHost);
		urlComp.lpszUrlPath      = wszPath;
		urlComp.dwUrlPathLength  = _countof(wszPath);

		if(!WinHttpCrackUrl(wstrUrl.c_str(), 0, 0, &urlComp)){
			m_uError.store(GetLastError(), std::memory_order_release);
			result = ERR_WININET;
			break;
		}

		const DWORD dwFlags = (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;

		hSession = WinHttpOpen(
			L"vsd_filter/1.0 (+https://github.com/yoshinrt/vsd)",
			WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
			WINHTTP_NO_PROXY_NAME,
			WINHTTP_NO_PROXY_BYPASS,
			0
		);
		if(!hSession){
			m_uError.store(GetLastError(), std::memory_order_release);
			result = ERR_WININET;
			break;
		}

		WinHttpSetTimeouts(
			hSession,
			HTTP_RESOLVE_TIMEOUT_MS,
			HTTP_CONNECT_TIMEOUT_MS,
			HTTP_SEND_TIMEOUT_MS,
			HTTP_RECEIVE_TIMEOUT_MS
		);

		if(cancelToken->load(std::memory_order_acquire) || gen != m_uAsyncGen.load(std::memory_order_acquire)){
			result = ERR_WININET;
			break;
		}

		hConnect = WinHttpConnect(hSession, wszHost, urlComp.nPort, 0);
		if(!hConnect){
			m_uError.store(GetLastError(), std::memory_order_release);
			result = ERR_WININET;
			break;
		}

		hRequest = WinHttpOpenRequest(
			hConnect, L"GET", wszPath,
			nullptr, WINHTTP_NO_REFERER,
			WINHTTP_DEFAULT_ACCEPT_TYPES, dwFlags
		);
		if(!hRequest){
			m_uError.store(GetLastError(), std::memory_order_release);
			result = ERR_WININET;
			break;
		}

		if(
			!WinHttpSendRequest(
				hRequest,
				WINHTTP_NO_ADDITIONAL_HEADERS, 0,
				WINHTTP_NO_REQUEST_DATA, 0, 0, 0
			) ||
			!WinHttpReceiveResponse(hRequest, nullptr)
		){
			m_uError.store(GetLastError(), std::memory_order_release);
			result = ERR_WININET;
			break;
		}

		// HTTP ステータスコード取得
		DWORD dwStatusCode = 0;
		DWORD dwStatusSize = sizeof(dwStatusCode);
		if(WinHttpQueryHeaders(
			hRequest,
			WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
			WINHTTP_HEADER_NAME_BY_INDEX,
			&dwStatusCode, &dwStatusSize, WINHTTP_NO_HEADER_INDEX
		)){
			m_iHttpStatus.store(static_cast<int>(dwStatusCode), std::memory_order_release);
		}

		// Content-Length が取得できれば事前に領域を予約
		DWORD dwContentLength = 0;
		DWORD dwLenSize = sizeof(dwContentLength);
		if(
			WinHttpQueryHeaders(
				hRequest,
				WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
				WINHTTP_HEADER_NAME_BY_INDEX,
				&dwContentLength, &dwLenSize, WINHTTP_NO_HEADER_INDEX
			) &&
			dwContentLength > 0 &&
			dwContentLength <= HTTP_MAX_RESERVE_BYTES
		){
			m_vecData.reserve(dwContentLength);
		}

		// オープンしたURLからデータを読み込む
		DWORD dwReadSize = 0;
		BOOL  bResult    = FALSE;
		do{
			if(cancelToken->load(std::memory_order_acquire) || gen != m_uAsyncGen.load(std::memory_order_acquire)){
				result = ERR_WININET;
				break;
			}

			DWORD dwAvail = 0;
			bResult = WinHttpQueryDataAvailable(hRequest, &dwAvail);
			if(!bResult){
				m_uError.store(GetLastError(), std::memory_order_release);
				result = ERR_WININET;
				break;
			}
			if(dwAvail == 0) break;

			const size_t offset = m_vecData.size();
			m_vecData.resize(offset + dwAvail);
			bResult = WinHttpReadData(hRequest, m_vecData.data() + offset, dwAvail, &dwReadSize);
			if(!bResult){
				m_uError.store(GetLastError(), std::memory_order_release);
				m_vecData.resize(offset);
				result = ERR_WININET;
				break;
			}
			m_vecData.resize(offset + dwReadSize);

		}while(dwReadSize > 0);

	}while(0);

	if(hRequest) WinHttpCloseHandle(hRequest);
	if(hConnect) WinHttpCloseHandle(hConnect);
	if(hSession) WinHttpCloseHandle(hSession);

	#ifdef DEBUG
		DebugMsgD("CHttpClient: finished in %dms (http=%d, err=%u)\n",
			GetTickCount() - uStartTime,
			m_iHttpStatus.load(std::memory_order_relaxed),
			m_uError.load(std::memory_order_relaxed)
		);
	#endif

	return result;
}
