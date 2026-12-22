# Run from the assignment folder after building the selected preset.
if(NOT PRESET MATCHES "^(debug|release)$")
    message(FATAL_ERROR "Specify -DPRESET=debug or -DPRESET=release")
endif()
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
string(RANDOM suffix)
set(work "${root}/build/phase4_1/missing-${suffix}")
file(MAKE_DIRECTORY "${work}/assets/textures")
file(COPY "${root}/shaders" DESTINATION "${work}")
file(COPY "${root}/assets/textures/container2.png"
          "${root}/assets/textures/container2_specular.png"
     DESTINATION "${work}/assets/textures")
execute_process(COMMAND "${root}/build/${PRESET}/emission_maps.exe" --smoke-test
                WORKING_DIRECTORY "${work}" RESULT_VARIABLE status ERROR_VARIABLE error)
if(NOT status STREQUAL "1" OR NOT error MATCHES "Texture load failed: assets/textures/matrix[.]jpg")
    message(FATAL_ERROR "Unexpected exit ${status} or diagnostic: ${error}")
endif()
message(STATUS "${PRESET} missing texture test passed (exit 1). ${error}")
