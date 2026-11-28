#include "StdAfx.h"
#include "CVsdParam.h"
#include "util.h"

namespace {

bool IsSpace(char c) {
	return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// ソース全体から VSDFilter( ... ) の中身を抽出する
bool ExtractVsdFilterBody(const std::string& strSource, std::string& strOutBody) {
	const std::string strTarget = "VSDFilter";
	size_t pos = 0;

	while ((pos = strSource.find(strTarget, pos)) != std::string::npos) {
		if (pos > 0) {
			unsigned char prev = static_cast<unsigned char>(strSource[pos - 1]);
			if (std::isalnum(prev) || prev == '_') {
				pos += strTarget.size();
				continue;
			}
		}

		size_t i = pos + strTarget.size();
		if (i < strSource.size()) {
			unsigned char next = static_cast<unsigned char>(strSource[i]);
			if (std::isalnum(next) || next == '_') {
				pos += strTarget.size();
				continue;
			}
		}

		while (i < strSource.size() && IsSpace(strSource[i])) {
			++i;
		}

		if (i >= strSource.size() || strSource[i] != '(') {
			pos += strTarget.size();
			continue;
		}

		++i;
		size_t start = i;
		bool inString = false;
		int depth = 1;

		for (; i < strSource.size(); ++i) {
			char c = strSource[i];
			if (c == '"') {
				inString = !inString;
			} else if (!inString) {
				if (c == '(') {
					++depth;
				} else if (c == ')') {
					--depth;
					if (depth == 0) {
						strOutBody = strSource.substr(start, i - start);
						return true;
					}
				}
			}
		}

		return false;
	}

	return false;
}

// "..." 文字列リテラルを読み込む（'\' はエスケープ文字ではない）
bool ParseStringLiteral(const std::string& strText, size_t& pos, std::string& strOutStr) {
	if (pos >= strText.size() || strText[pos] != '"') {
		return false;
	}
	++pos;
	size_t start = pos;
	while (pos < strText.size() && strText[pos] != '"') {
		++pos;
	}
	if (pos >= strText.size() || strText[pos] != '"') {
		return false;
	}
	strOutStr = strText.substr(start, pos - start);
	++pos;
	return true;
}

// 非文字列トークン（識別子や数値）を読み込む
bool ParsePlainToken(const std::string& strText, size_t& pos, std::string& strOutTok) {
	size_t start = pos;
	while (pos < strText.size()) {
		char c = strText[pos];
		if (IsSpace(c) || c == '=' || c == ',' || c == '"') {
			break;
		}
		++pos;
	}
	if (pos == start) {
		return false;
	}
	strOutTok = strText.substr(start, pos - start);
	return true;
}

bool ParseInt(const std::string& strText, int& outVal) {
	if (strText.empty()) return false;
	char* endPtr = nullptr;
	long v = std::strtol(strText.c_str(), &endPtr, 10);
	if (endPtr == strText.c_str() || *endPtr != '\0') {
		return false;
	}
	outVal = static_cast<int>(v);
	return true;
}

bool ParseBool(const std::string& strText, bool& outVal) {
	if (strText == "0") {
		outVal = false;
		return true;
	}
	if (strText == "1") {
		outVal = true;
		return true;
	}
	return false;
}

void ParseMarkList(const std::string& strMark, std::vector<int>& outMark) {
	outMark.clear();
	if (strMark.empty()) {
		return;
	}
	std::stringstream ss(strMark);
	std::string strItem;
	while (std::getline(ss, strItem, ',')) {
		size_t b = 0;
		while (b < strItem.size() && IsSpace(strItem[b])) ++b;
		size_t e = strItem.size();
		while (e > b && IsSpace(strItem[e - 1])) --e;
		if (b < e) {
			int v = 0;
			if (ParseInt(strItem.substr(b, e - b), v)) {
				outMark.push_back(v);
			}
		}
	}
}

template <typename T>
bool AssignValue(T& dst, const std::string& strRawVal, bool isQuoted);

template <>
bool AssignValue<std::wstring>(std::wstring& dst, const std::string& strRawVal, bool isQuoted) {
	if (!isQuoted) {
		return false;
	}
	dst = AnsiToWide(strRawVal);
	return true;
}

template <>
bool AssignValue<int>(int& dst, const std::string& strRawVal, bool) {
	int iv = 0;
	if (!ParseInt(strRawVal, iv)) {
		return false;
	}
	dst = iv;
	return true;
}

template <>
bool AssignValue<bool>(bool& dst, const std::string& strRawVal, bool) {
	bool bv = false;
	if (!ParseBool(strRawVal, bv)) {
		return false;
	}
	dst = bv;
	return true;
}

template <typename T>
std::string FormatValue(const T& val);

template <>
std::string FormatValue<std::wstring>(const std::wstring& val) {
	return "\"" + WideToAnsi(val) + "\"";
}

template <>
std::string FormatValue<int>(const int& val) {
	return std::to_string(val);
}

template <>
std::string FormatValue<bool>(const bool& val) {
	return val ? "1" : "0";
}

bool AssignByConfigName(
	CVsdParam& self,
	const std::string& strName,
	const std::string& strRawVal,
	bool isQuoted)
{
	#define DEF_PARAM_STR(cfg_name, type, var_name, init, ...) \
		if (strName == (#cfg_name)) { \
			AssignValue(self.var_name, strRawVal, isQuoted); \
			return true; \
		}
	#define DEF_PARAM_TRK DEF_PARAM_STR
	#define DEF_PARAM_CHK DEF_PARAM_STR
	#define DEF_PARAM_SDW DEF_PARAM_STR
	#include "def_param.h"

	return false;
}

void AppendDiffLines(const CVsdParam& self, std::vector<std::string>& strLines) {
	#define DEF_PARAM_STR(cfg_name, type, var_name, init, ...) \
		if (self.var_name != static_cast<type>(init)) { \
			strLines.push_back(std::string("\t") + (#cfg_name) + "=" + FormatValue(self.var_name)); \
		}
	#define DEF_PARAM_TRK DEF_PARAM_STR
	#define DEF_PARAM_CHK DEF_PARAM_STR
	#define DEF_PARAM_SDW DEF_PARAM_STR
	#include "def_param.h"
}

} // namespace

void CVsdParam::Initialize(){
	#define DEF_PARAM_STR(strName, type, var, init, ...)	var = init;
	#define DEF_PARAM_TRK	DEF_PARAM_STR
	#define DEF_PARAM_CHK	DEF_PARAM_STR
	#define DEF_PARAM_SDW	DEF_PARAM_STR
	#include "def_param.h"
	
	m_Mark.clear();
}

bool CVsdParam::Load(const wchar_t* wszCfgFile) {
	if (!wszCfgFile) {
		return false;
	}

	std::ifstream ifs(wszCfgFile, std::ios::in | std::ios::binary);
	if (!ifs.is_open()) {
		return false;
	}

	std::ostringstream buf;
	buf << ifs.rdbuf();
	std::string strContent = buf.str();

	std::string strBody;
	if (!ExtractVsdFilterBody(strContent, strBody)) {
		return false;
	}

	size_t pos = 0;
	const size_t n = strBody.size();
	
	Initialize();
	
	while (pos < n) {
		while (pos < n && (IsSpace(strBody[pos]) || strBody[pos] == ',')) {
			++pos;
		}
		if (pos >= n) {
			break;
		}

		std::string strName;
		if (!ParsePlainToken(strBody, pos, strName)) {
			++pos;
			continue;
		}

		while (pos < n && IsSpace(strBody[pos])) {
			++pos;
		}
		if (pos >= n || strBody[pos] != '=') {
			continue;
		}
		++pos;

		while (pos < n && IsSpace(strBody[pos])) {
			++pos;
		}
		if (pos >= n) {
			break;
		}

		bool isQuoted = (strBody[pos] == '"');
		std::string strRawVal;
		if (isQuoted) {
			if (!ParseStringLiteral(strBody, pos, strRawVal)) {
				return false;
			}
		} else {
			if (!ParsePlainToken(strBody, pos, strRawVal)) {
				return false;
			}
		}

		if (strName == "mark") {
			ParseMarkList(strRawVal, m_Mark);
			continue;
		}

		AssignByConfigName(*this, strName, strRawVal, isQuoted);
	}

	return true;
}

	bool CVsdParam::Save(const wchar_t* wszCfgFile, const wchar_t* wszMovieFile, int fpsDivident, int fpsDivisor) const {
	if (!wszCfgFile || !wszMovieFile || fpsDivisor == 0) {
		return false;
	}

	std::ofstream ofs(wszCfgFile, std::ios::out | std::ios::binary | std::ios::trunc);
	if (!ofs.is_open()) {
		return false;
	}

	std::vector<std::string> strLines;
	AppendDiffLines(*this, strLines);

	if (!m_Mark.empty()) {
		std::ostringstream markBuf;
		markBuf << "\tmark=\"";
		for (size_t i = 0; i < m_Mark.size(); ++i) {
			if (i > 0) {
				markBuf << ",";
			}
			markBuf << m_Mark[i];
		}
		markBuf << "\"";
		strLines.push_back(markBuf.str());
	}

	ofs << std::format(
		"DirectShowSource( \"{}\", pixel_type=\"YUY2\", fps={}.0/{} )\nVSDFilter( \\\n",
		WideToAnsi(wszMovieFile),
		fpsDivident,
		fpsDivisor
	);
	for (size_t i = 0; i < strLines.size(); ++i) {
		ofs << strLines[i];
		if (i + 1 < strLines.size()) {
			ofs << ",";
		}
		ofs << " \\\n";
	}
	ofs << ")\n";

	return ofs.good();
}
