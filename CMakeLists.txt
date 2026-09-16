file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

set(_serial_src
	src/CSerial.h
	src/SerialPort.cpp
	src/SerialPort.h
	src/rigSerial.cpp
	src/rigSerial.h
)
# Monitor window only when the app already loaded rigImGui. Do not
# add_subdirectory imgui from here - that would drag UI into Enttec / DMX.
if(TARGET rigImGui)
	list(APPEND _serial_src src/SerialMonitorWindow.cpp src/SerialMonitorWindow.h)
endif()

add_library(${PACK_NAME} STATIC ${_serial_src})
target_link_libraries(${PACK_NAME} PUBLIC rigkit)
if(TARGET rigImGui)
	target_link_libraries(${PACK_NAME} PUBLIC rigImGui)
	target_compile_definitions(${PACK_NAME} PRIVATE RIGSERIAL_HAS_IMGUI=1)
endif()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
message(STATUS "Configured pack: ${PACK_NAME}")
