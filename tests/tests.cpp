#include <gtest/gtest.h>
#include <vu/log/Logger.h>
#include <iostream>

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
		vu::log::logger()->addStream(std::cout, vu::log::LEVEL_ALL);
    return RUN_ALL_TESTS();
}
