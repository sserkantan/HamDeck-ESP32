#pragma once
#include "WiFiClientSecure.h"
#define HTTP_CODE_OK 200
struct HTTPClient { std::string _url, _ua, _body; int _code = 0; WiFiClient _st; void setTimeout(int) {} void setConnectTimeout(int) {} void useHTTP10(bool) {} void setReuse(bool) {} void addHeader(const char*, const char*) {} void collectHeaders(const char**, size_t) {}
  bool begin(WiFiClient&, const char* url) { _url = url; return true; } bool begin(WiFiClient& c, const String& url) { return begin(c, url.c_str()); }
  void setUserAgent(const char* ua) { _ua = ua; } int GET(); String getString() { return _body; } int getSize() { return (int)_body.size(); } int writeToStream(Stream* s) { return (int)s->write((const uint8_t*)_body.data(), _body.size()); }
  WiFiClient& getStream() { _st = WiFiClient(); _st.httpBody = &_body; _st.hp = 0; return _st; } WiFiClient* getStreamPtr() { getStream(); return &_st; } void end() {} };
