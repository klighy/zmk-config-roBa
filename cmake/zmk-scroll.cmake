configure_file("${CMAKE_CURRENT_LIST_DIR}/scroll_units.h" "${CMAKE_CURRENT_BINARY_DIR}/zmk-scroll/src/pointing/scroll_units.h" COPYONLY)
# Backport the scroll fixes to the v0.3 branch without changing the west checkout.
set(scroll_patch "${CMAKE_CURRENT_LIST_DIR}/zmk-scroll.patch")
set(scroll_build_dir "${CMAKE_CURRENT_BINARY_DIR}/zmk-scroll")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${scroll_patch}")
foreach(source IN ITEMS src/pointing/input_listener.c src/usb_hid.c)
  set(original "${APPLICATION_SOURCE_DIR}/${source}")
  configure_file("${original}" "${scroll_build_dir}/${source}" COPYONLY)
  set_source_files_properties("${original}" DIRECTORY "${APPLICATION_SOURCE_DIR}"
                              PROPERTIES HEADER_FILE_ONLY TRUE)
endforeach()

find_package(Git REQUIRED)
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
          "${GIT_EXECUTABLE}" apply "${scroll_patch}"
  WORKING_DIRECTORY "${scroll_build_dir}"
  COMMAND_ERROR_IS_FATAL ANY
)

target_sources(app PRIVATE "${scroll_build_dir}/src/pointing/input_listener.c")
target_sources_ifdef(CONFIG_ZMK_USB app PRIVATE "${scroll_build_dir}/src/usb_hid.c")

# Diagnostic build only. Keep BLE selected while the USB console is attached.
if(ROBA_SCROLL_TRACE)
  set(trace_patch "${CMAKE_CURRENT_LIST_DIR}/scroll-trace.patch")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${trace_patch}")
  foreach(source IN ITEMS src/hog.c src/endpoints.c)
    set(original "${APPLICATION_SOURCE_DIR}/${source}")
    configure_file("${original}" "${scroll_build_dir}/${source}" COPYONLY)
    set_source_files_properties("${original}" DIRECTORY "${APPLICATION_SOURCE_DIR}"
                                PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(app PRIVATE "${scroll_build_dir}/${source}")
  endforeach()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
            "${GIT_EXECUTABLE}" apply "${trace_patch}"
    WORKING_DIRECTORY "${scroll_build_dir}"
    COMMAND_ERROR_IS_FATAL ANY
  )
  zephyr_compile_definitions(ROBA_SCROLL_TRACE=1)
endif()

# Separate experimental image only. Keep the regular and trace images unchanged.
if(ROBA_MAC64_EXPERIMENT)
  if(ROBA_MAC64_SLOWER)
    zephyr_compile_definitions(ROBA_MAC64_SLOWER=1)
  endif()
  set(mac_patch "${CMAKE_CURRENT_LIST_DIR}/mac64.patch")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${mac_patch}")
  configure_file("${APPLICATION_SOURCE_DIR}/include/zmk/hid.h"
                 "${scroll_build_dir}/include/zmk/hid.h" COPYONLY)
  set(rm_source "src/pointing/resolution_multipliers.c")
  configure_file("${APPLICATION_SOURCE_DIR}/${rm_source}" "${scroll_build_dir}/${rm_source}" COPYONLY)
  set_source_files_properties("${APPLICATION_SOURCE_DIR}/${rm_source}"
                              DIRECTORY "${APPLICATION_SOURCE_DIR}" PROPERTIES HEADER_FILE_ONLY TRUE)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
            "${GIT_EXECUTABLE}" apply "${mac_patch}"
    WORKING_DIRECTORY "${scroll_build_dir}"
    COMMAND_ERROR_IS_FATAL ANY
  )
  target_include_directories(app BEFORE PRIVATE "${scroll_build_dir}/include")
  target_include_directories(zephyr_interface BEFORE INTERFACE "${scroll_build_dir}/include")
  target_sources(app PRIVATE "${scroll_build_dir}/${rm_source}")
endif()

if(ROBA_SCROLL_TUNE)
  target_sources(app PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../drivers/pmw3610/src/scroll_speed.c")
  target_compile_definitions(app PRIVATE ROBA_SCROLL_TUNE=1)
endif()
