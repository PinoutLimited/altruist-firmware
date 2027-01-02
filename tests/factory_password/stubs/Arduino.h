#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#define F(x) x
#define PROGMEM
class String : public std::string {
public:
	using std::string::string;
	String() = default;
	String(const std::string& s) : std::string(s) {}
	explicit String(int n) : std::string(std::to_string(n)) {}
};
struct FakeSerial {
	std::string in, out;
	bool available() const { return !in.empty(); }
	int read() { const uint8_t c = in[0]; in.erase(0, 1); return c; }
	void write(uint8_t c) { out.push_back((char)c); }
	void write(char c) { out.push_back(c); }
	void write(int c) { out.push_back((char)c); }
	void write(const uint8_t* p, size_t n) { out.append((const char*)p, n); }
	void flush() {}
};
extern FakeSerial Serial;
unsigned long millis();
void delay(unsigned long);
