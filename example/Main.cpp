/**
 * @file Main.cpp
 * @author Adrian Szczepanski
 * @date 2026-03-09
 */

#include <iostream>
#include <iomanip>

#include "SerialImpl.hpp"

int main(int argc, char* argv[])
{
	if(argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " </dev/ttyX>" << std::endl;
	}

	SerialImpl serial(argv[1]);

	while(true)
	{
		auto input = serial.read();

		if(input.empty())
			continue;

		for(auto& byte : input)
			std::cout << std::setw(2) << std::setfill('0') << std::hex << (int)byte << ' ';

		std::cout << std::endl;
	}

	return 0;
}
