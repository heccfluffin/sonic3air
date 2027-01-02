// Host test: a PC's sockets are always there
#pragma once

#include <cstdint>


class Sockets
{
public:
	class Use
	{
	public:
		explicit Use(bool evenIfClosing = false)  { (void)evenIfClosing; }
		~Use()  {}
		bool isValid() const  { return true; }
	};
	static bool isClosingWanted()  { return false; }
	static uint32_t getGeneration()  { return 1; }
};
