include("${CMAKE_CURRENT_LIST_DIR}/rule.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/file.cmake")

set(Lab2Project_default_library_list )

# Handle files with suffix s, for group default-XC32
if(Lab2Project_default_default_XC32_FILE_TYPE_assemble)
add_library(Lab2Project_default_default_XC32_assemble OBJECT ${Lab2Project_default_default_XC32_FILE_TYPE_assemble})
    Lab2Project_default_default_XC32_assemble_rule(Lab2Project_default_default_XC32_assemble)
    list(APPEND Lab2Project_default_library_list "$<TARGET_OBJECTS:Lab2Project_default_default_XC32_assemble>")

endif()

# Handle files with suffix S, for group default-XC32
if(Lab2Project_default_default_XC32_FILE_TYPE_assembleWithPreprocess)
add_library(Lab2Project_default_default_XC32_assembleWithPreprocess OBJECT ${Lab2Project_default_default_XC32_FILE_TYPE_assembleWithPreprocess})
    Lab2Project_default_default_XC32_assembleWithPreprocess_rule(Lab2Project_default_default_XC32_assembleWithPreprocess)
    list(APPEND Lab2Project_default_library_list "$<TARGET_OBJECTS:Lab2Project_default_default_XC32_assembleWithPreprocess>")

endif()

# Handle files with suffix [cC], for group default-XC32
if(Lab2Project_default_default_XC32_FILE_TYPE_compile)
add_library(Lab2Project_default_default_XC32_compile OBJECT ${Lab2Project_default_default_XC32_FILE_TYPE_compile})
    Lab2Project_default_default_XC32_compile_rule(Lab2Project_default_default_XC32_compile)
    list(APPEND Lab2Project_default_library_list "$<TARGET_OBJECTS:Lab2Project_default_default_XC32_compile>")

endif()

# Handle files with suffix cpp, for group default-XC32
if(Lab2Project_default_default_XC32_FILE_TYPE_compile_cpp)
add_library(Lab2Project_default_default_XC32_compile_cpp OBJECT ${Lab2Project_default_default_XC32_FILE_TYPE_compile_cpp})
    Lab2Project_default_default_XC32_compile_cpp_rule(Lab2Project_default_default_XC32_compile_cpp)
    list(APPEND Lab2Project_default_library_list "$<TARGET_OBJECTS:Lab2Project_default_default_XC32_compile_cpp>")

endif()

# Handle files with suffix [cC], for group default-XC32
if(Lab2Project_default_default_XC32_FILE_TYPE_dependentObject)
add_library(Lab2Project_default_default_XC32_dependentObject OBJECT ${Lab2Project_default_default_XC32_FILE_TYPE_dependentObject})
    Lab2Project_default_default_XC32_dependentObject_rule(Lab2Project_default_default_XC32_dependentObject)
    list(APPEND Lab2Project_default_library_list "$<TARGET_OBJECTS:Lab2Project_default_default_XC32_dependentObject>")

endif()


# Main target for this project
add_executable(Lab2Project_default_image_lKoZNn7i ${Lab2Project_default_library_list})

set_target_properties(Lab2Project_default_image_lKoZNn7i PROPERTIES
    OUTPUT_NAME "default"
    SUFFIX ".elf"
    RUNTIME_OUTPUT_DIRECTORY "${Lab2Project_default_output_dir}")
target_link_libraries(Lab2Project_default_image_lKoZNn7i PRIVATE ${Lab2Project_default_default_XC32_FILE_TYPE_link})
# Add the link options from the rule file.
Lab2Project_default_link_rule( Lab2Project_default_image_lKoZNn7i)

# Add bin2hex target for converting built file to a .hex file.
string(REGEX REPLACE [.]elf$ .hex Lab2Project_default_image_name_hex ${Lab2Project_default_image_name})
add_custom_target(Lab2Project_default_Bin2Hex ALL
    COMMAND ${MP_BIN2HEX} \"${Lab2Project_default_output_dir}/${Lab2Project_default_image_name}\"
    BYPRODUCTS ${Lab2Project_default_output_dir}/${Lab2Project_default_image_name_hex}
    COMMENT "Convert built file to .hex")
add_dependencies(Lab2Project_default_Bin2Hex Lab2Project_default_image_lKoZNn7i)




