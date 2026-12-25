/*****************************************************************************
	
	VSD -- vehicle data logger system  Copyright(C) by DDS
	
	CHttpClient.h - WinHTTP client (sync / async)
	
*****************************************************************************/

#pragma once

//////////////////////////////////////////////////////////////////////////////

class CHttpClient {
  public:
	enum {
		Sync  = 0,
		Async = 1,
	};

	enum {
		Idle      = 0,
		Loading   = 1,
		Completed = 2,
		Failed    = 3,
		Cancelled = 4,
	};

	CHttpClient();
	~CHttpClient();

	CHttpClient(const CHttpClient&)            = delete;
	CHttpClient& operator=(const CHttpClient&) = delete;

	// Request URL synchronously or asynchronously.
	// Returns ERR_OK on success (or async launch success), error_code otherwise.
	// Fails immediately if an async request is already running.
	UINT Request(LPCWSTR wszUrl, UINT mode = Sync);
	UINT Request(	// !js_func
		const std::string& strUrl,
		UINT mode = Sync	// !default:0
	);

	using CompleteCallback = std::function<void(UINT uStatus)>;
	UINT RequestAsync(LPCWSTR wszUrl, CompleteCallback onComplete);

	// Cancel ongoing async request (if any) and wait for thread exit.
	void Dispose(); // !js_func

	UINT GetStatus() const { return m_eStatus.load(std::memory_order_acquire); }	// !js_var:Status
	int GetHttpStatus() const;			// !js_var:HttpStatus
	UINT GetError() const;				// !js_var:Error

	std::string GetText() const;			// !js_var:Text
	const std::vector<uint8_t>& GetData() const {
		return m_vecData;
	}

	// Wait for async request completion.
	UINT WaitAsyncComplete();

  private:
	UINT RequestInternal(LPCWSTR wszUrl, UINT mode, CompleteCallback onComplete);
	UINT ExecuteSync(
		const std::wstring& wstrUrl,
		uint64_t gen,
		const std::shared_ptr<std::atomic<bool>>& cancelToken
	);

	std::atomic<UINT>   m_eStatus{ Idle };
	std::atomic<int>      m_iHttpStatus{ 0 };
	std::atomic<uint32_t> m_uError{ 0 };
	std::atomic<uint64_t> m_uAsyncGen{ 0 };

	std::shared_ptr<std::atomic<bool>> m_AsyncCancel;
	std::vector<uint8_t>               m_vecData;

	mutable std::mutex      m_Mutex;
	std::condition_variable m_CondVar;
	std::thread             m_Thread;
	bool                    m_bLoading = false;
};
