# The timetable as a macOS app, Timetable.app: the portable code in ../src with the macOS base in this folder, in an
# AppKit window. Build and run with ../tools/run-mac.sh.
cmake_minimum_required(VERSION 3.20)
set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0) # [NSApp activate]
project(timetable CXX OBJCXX)

set(CMAKE_CXX_STANDARD 20) # designated initializers
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH ROOT)
set(SRC ${ROOT}/src)
# Everything in src/ but the board's base (src/arduino).
file(GLOB_RECURSE PORTABLE_SOURCES CONFIGURE_DEPENDS ${SRC}/*.cpp)
list(FILTER PORTABLE_SOURCES EXCLUDE REGEX "^${SRC}/arduino/")
file(GLOB MAC_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/*.mm)

add_executable(timetable MACOSX_BUNDLE ${PORTABLE_SOURCES} ${MAC_SOURCES})
set_target_properties(timetable PROPERTIES
  OUTPUT_NAME Timetable
  MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in
  MACOSX_BUNDLE_BUNDLE_NAME Timetable
  MACOSX_BUNDLE_GUI_IDENTIFIER com.amateurinmotion.timetable
  MACOSX_BUNDLE_SHORT_VERSION_STRING 1.0
  MACOSX_BUNDLE_BUNDLE_VERSION 1)
target_include_directories(timetable PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/shim) # Arduino.h
target_compile_options(timetable PRIVATE -Wall -Wno-unused-parameter)
target_link_libraries(timetable PRIVATE "-framework AppKit" "-framework QuartzCore")

# Signs the whole bundle after every build; the linker only signs the executable. "-" is ad-hoc: no certificate, enough
# to run on this Mac.
set(CODESIGN_IDENTITY "-" CACHE STRING "codesign identity for Timetable.app; - is ad-hoc")
add_custom_command(TARGET timetable POST_BUILD
  COMMAND codesign --force --sign "${CODESIGN_IDENTITY}" "$<TARGET_BUNDLE_DIR:timetable>"
  COMMENT "Signing Timetable.app (${CODESIGN_IDENTITY})"
  VERBATIM)
