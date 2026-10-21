set(DEPENDENT_MP_BIN2HEXLab2Project_default_lKoZNn7i "/Applications/microchip/xc32/v6.00/bin/xc32-bin2hex")
set(DEPENDENT_DEPENDENT_TARGET_ELFLab2Project_default_lKoZNn7i "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Lab2Project/default.elf")
set(DEPENDENT_TARGET_DIRLab2Project_default_lKoZNn7i "${CMAKE_CURRENT_LIST_DIR}/../../../../out/Lab2Project")
set(DEPENDENT_BYPRODUCTSLab2Project_default_lKoZNn7i ${DEPENDENT_TARGET_DIRLab2Project_default_lKoZNn7i}/${sourceFileNameLab2Project_default_lKoZNn7i}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRLab2Project_default_lKoZNn7i}/${sourceFileNameLab2Project_default_lKoZNn7i}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXLab2Project_default_lKoZNn7i} --image ${DEPENDENT_DEPENDENT_TARGET_ELFLab2Project_default_lKoZNn7i} --image-generated-c ${sourceFileNameLab2Project_default_lKoZNn7i}.c --image-generated-h ${sourceFileNameLab2Project_default_lKoZNn7i}.h --image-copy-mode ${modeLab2Project_default_lKoZNn7i} --image-offset ${addressLab2Project_default_lKoZNn7i} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRLab2Project_default_lKoZNn7i}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFLab2Project_default_lKoZNn7i})
add_custom_target(
    dependent_produced_source_artifactLab2Project_default_lKoZNn7i 
    DEPENDS ${DEPENDENT_TARGET_DIRLab2Project_default_lKoZNn7i}/${sourceFileNameLab2Project_default_lKoZNn7i}.c
    )
