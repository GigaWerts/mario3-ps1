cmake_minimum_required(VERSION 3.21)

project(
	mario3
	LANGUAGES    CXX
	VERSION      1.0.0
	DESCRIPTION  "Super Mario Pros 3 clone - PlayStation 1 port (personal study project)"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

file(GLOB_RECURSE _sources CONFIGURE_DEPENDS
	${PROJECT_SOURCE_DIR}/src/*.cpp
)

psn00bsdk_add_executable(mario3 GPREL ${_sources})

target_include_directories(mario3 PRIVATE
	${PROJECT_SOURCE_DIR}/src
	${PROJECT_SOURCE_DIR}/src/compat
)

target_compile_options(mario3 PRIVATE
	-Wno-write-strings
	-Wno-narrowing
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-format
	-Wno-pointer-arith
	-Wno-register
	-fpermissive
)

psn00bsdk_add_cd_image(
	mario3iso
	mario3
	${PROJECT_SOURCE_DIR}/iso/iso.xml
	DEPENDS mario3 ${PROJECT_SOURCE_DIR}/build/assets.bin
)
