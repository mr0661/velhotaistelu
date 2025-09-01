build_type ?= Release
build_dir=$(shell echo build-${build_type} | tr '[:upper:]' '[:lower:]')

DIRS=src tests
CMAKE_LISTS := $(shell find ${DIRS} -name "CMakeLists.txt")
SOURCE_FILES := $(shell find ${DIRS} -name "*.cpp" -or -name '*.h' -or -name "*.hpp")
filter=*

init: ${build_dir}/init
build: ${build_dir}/build
run: ${build_dir}/build
	@${build_dir}/velhotaistelu
test: ${build_dir}/build
	@${build_dir}/velho_tests --gtest_filter=$(filter)
format:
	@find src/ tests/ -name "*.cpp" -or -name "*.h" | xargs clang-format -i
	@find -name "CMakeLists.txt" | xargs cmake-format -i

CONAN_CMD = conan install . --output-folder ${build_dir} -s build_type=${build_type}
CMAKE_CMD = cmake -S . -B ${build_dir}/ -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_BUILD_TYPE=${build_type} -DCMAKE_EXPORT_COMPILE_COMMANDS=1 -DCMAKE_TOOLCHAIN_FILE=${build_dir}/conan_toolchain.cmake
GET_NANS = python ../nonancientscriptsketch/generate_nans.py nans -o ${build_dir}/nans
COMPILE_CMD = MAKEFLAGS=--no-print-directory cmake --build ${build_dir} -j 16
PREP_LS_CMD = cp ${build_dir}/compile_commands.json .
init_dry:
	@echo "${CONAN_CMD} && ${CMAKE_CMD}"
build_dry:
	@echo "${COMPILE_CMD} && ${PREP_LS_CMD}"
build_missing:
	@${CONAN_CMD} --build=missing
${build_dir}/init: conanfile.py CMakeLists.txt $(CMAKE_LISTS)
	@${CONAN_CMD} && ${GET_NANS} && ${CMAKE_CMD} && touch ${build_dir}/init
${build_dir}/build: ${build_dir}/init $(SOURCE_FILES)
	@${COMPILE_CMD} && ${PREP_LS_CMD} && touch ${build_dir}/build
