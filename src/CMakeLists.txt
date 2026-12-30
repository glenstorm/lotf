set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_executable(${PROJECT_NAME} main.cpp Options.cpp Fly.cpp Flies.cpp Game.cpp)

if(WIN32)
	set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
	Qt5::Widgets
	Qt5::Qml
	Qt5::Quick
	Qt5::QuickControls2
	Threads::Threads
)

if(TARGET Boost::filesystem AND TARGET Boost::log)
	target_link_libraries(${PROJECT_NAME} PRIVATE Boost::filesystem Boost::log)
else()
	target_include_directories(${PROJECT_NAME} PRIVATE ${Boost_INCLUDE_DIRS})
	target_link_libraries(${PROJECT_NAME} PRIVATE ${Boost_LIBRARIES})
endif()

if(WIN32)
	target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::WinMain)
endif()

add_custom_target(run
	COMMAND $<TARGET_FILE:${PROJECT_NAME}>
	DEPENDS ${PROJECT_NAME}
	USES_TERMINAL
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
)

if(NOT WIN32)
	add_custom_target(gdb
		gdb --directory=${CMAKE_SOURCE_DIR} $<TARGET_FILE:${PROJECT_NAME}>
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		DEPENDS ${PROJECT_NAME}
		USES_TERMINAL
	)

	add_custom_target(cgdb
		cgdb -- --directory=${CMAKE_SOURCE_DIR} $<TARGET_FILE:${PROJECT_NAME}>
		DEPENDS ${PROJECT_NAME}
		USES_TERMINAL
	)

	add_custom_target(gdbgui
		nemiver -- --directory=${CMAKE_SOURCE_DIR} $<TARGET_FILE:${PROJECT_NAME}>
		DEPENDS ${PROJECT_NAME}
		USES_TERMINAL
	)
endif()

if(WIN32)
	get_target_property(_lotf_qmake Qt5::qmake IMPORTED_LOCATION)
	get_filename_component(_lotf_qt_bin "${_lotf_qmake}" DIRECTORY)
	find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_lotf_qt_bin}")

	if(WINDEPLOYQT_EXECUTABLE)
		add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
			COMMAND "${WINDEPLOYQT_EXECUTABLE}"
				--qmldir "${CMAKE_SOURCE_DIR}/src/qml"
				--no-translations
				"$<TARGET_FILE:${PROJECT_NAME}>"
			COMMENT "Deploying Qt runtime with windeployqt"
		)
	endif()

	# Copy Boost DLLs next to the executable so the app can start from the build tree.
	add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_RUNTIME_DLLS:${PROJECT_NAME}>
			$<TARGET_FILE_DIR:${PROJECT_NAME}>
		COMMAND_EXPAND_LISTS
		COMMENT "Copying runtime DLLs"
	)
endif()

file(GLOB_RECURSE QML_FILES
	FOLLOW_SYMLINKS
	LIST_DIRECTORIES false
	*.qml)

add_subdirectory(qml)
