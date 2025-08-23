#include <gtest/gtest.h>
#include <iostream>
#include <vu/log/Logger.h>

int main(int argc, char** argv) {
	::testing::InitGoogleTest(&argc, argv);
	vu::log::logger()->addStream(std::cout, vu::log::LEVEL_INFO);
	return RUN_ALL_TESTS();
}
