cmake_minimum_required(VERSION 3.21)

project(loft LANGUAGES CXX)

enable_testing()

set(PROJECT_VERSION_MAJOR 0)
set(PROJECT_VERSION_MINOR 0)
set(PROJECT_VERSION_MAINTENANCE 0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
	add_compile_options(/W4 /permissive- /utf-8 /EHsc)
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
	add_compile_options(-Wextra -Wunused -Weffc++ -Wall -pedantic -fdiagnostics-color=always)
endif()

# Help Windows developers who installed Qt/Boost outside the default CMake search paths.
if(WIN32)
	if(NOT Qt5_DIR)
		set(_lotf_qt_hints
			"$ENV{Qt5_DIR}"
			"$ENV{QTDIR}"
			"C:/tools/Qt/5.15.2/msvc2019_64"
			"C:/Qt/5.15.2/msvc2019_64"
			"$ENV{USERPROFILE}/Qt/5.15.2/msvc2019_64"
		)
		file(GLOB _lotf_qt_glob
			"C:/tools/Qt/5.*/msvc*_64"
			"C:/Qt/5.*/msvc*_64"
			"$ENV{USERPROFILE}/Qt/5.*/msvc*_64"
		)
		list(APPEND _lotf_qt_hints ${_lotf_qt_glob})
		foreach(_lotf_qt_root ${_lotf_qt_hints})
			if(_lotf_qt_root AND EXISTS "${_lotf_qt_root}/lib/cmake/Qt5/Qt5Config.cmake")
				list(PREPEND CMAKE_PREFIX_PATH "${_lotf_qt_root}")
				break()
			endif()
		endforeach()
	endif()

	if(NOT BOOST_ROOT AND NOT Boost_ROOT)
		if(EXISTS "C:/tools/boost-1.93.0-msvc-x64/lib/cmake")
			set(BOOST_ROOT "C:/tools/boost-1.93.0-msvc-x64")
		elseif(DEFINED ENV{BOOST_ROOT} AND EXISTS "$ENV{BOOST_ROOT}")
			set(BOOST_ROOT "$ENV{BOOST_ROOT}")
		elseif(EXISTS "C:/tools/boost_1_93_0")
			set(BOOST_ROOT "C:/tools/boost_1_93_0")
		endif()
	endif()

	if(BOOST_ROOT AND EXISTS "${BOOST_ROOT}")
		set(Boost_ROOT "${BOOST_ROOT}")
		list(PREPEND CMAKE_PREFIX_PATH "${BOOST_ROOT}")
		if(EXISTS "${BOOST_ROOT}/lib/cmake")
			file(GLOB _lotf_boost_cmake "${BOOST_ROOT}/lib/cmake/Boost-*")
			if(_lotf_boost_cmake)
				list(GET _lotf_boost_cmake 0 Boost_DIR)
			endif()
		elseif(EXISTS "${BOOST_ROOT}/stage/lib/cmake")
			file(GLOB _lotf_boost_cmake "${BOOST_ROOT}/stage/lib/cmake/Boost-*")
			if(_lotf_boost_cmake)
				list(GET _lotf_boost_cmake 0 Boost_DIR)
			endif()
			set(BOOST_LIBRARYDIR "${BOOST_ROOT}/stage/lib")
		endif()
	endif()

	set(Boost_USE_STATIC_LIBS OFF)
	set(Boost_USE_MULTITHREADED ON)
	set(Boost_USE_STATIC_RUNTIME OFF)
endif()

find_package(Qt5 REQUIRED COMPONENTS Widgets Qml Quick QuickControls2 LinguistTools)
find_package(Threads REQUIRED)
if(POLICY CMP0167)
	cmake_policy(SET CMP0167 NEW)
endif()
find_package(Boost REQUIRED COMPONENTS filesystem log)

find_program(CCACHE_FOUND ccache)
if(CCACHE_FOUND)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
	set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif()

add_compile_definitions(BOOST_LOG_DYN_LINK)
if(WIN32)
	add_compile_definitions(BOOST_ALL_DYN_LINK)
endif()

add_subdirectory(src)
