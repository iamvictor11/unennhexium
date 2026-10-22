function(target_setup TARGET_NAME)
    add_executable(${TARGET_NAME} "main/${TARGET_NAME}.cxx")
    set_target_properties(${TARGET_NAME}
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}/examples"
        CMAKE_LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_DIR}/examples"
        CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${INT_DIR}/examples"
    )
    target_compile_definitions(${TARGET_NAME}
    PRIVATE
        TEST_BUILD_DEBUG=$<IF:$<CONFIG:Debug>,1,0>
        TEST_BUILD_RELEASE=$<IF:$<CONFIG:Release>,1,0>
    )
    target_include_directories(${TARGET_NAME}
    PUBLIC
        "include"
        "src"
    )
    target_sources(${TARGET_NAME}
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/kawaii.impl.cxx"
    )
    target_link_libraries(${TARGET_NAME}
    PUBLIC
        kawaii
    )
    set_property(TARGET ${TARGET_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    target_compile_options(${TARGET_NAME}
    PRIVATE
        $<$<CONFIG:Debug>:
            -O0
            -g
        >
        $<$<CONFIG:Release>:
            -O3
            -DNDEBUG
            -fomit-frame-pointer
            -fno-semantic-interposition
            -ffunction-sections
            -fdata-sections
        >
    )
    target_link_options(${TARGET_NAME}
    PRIVATE
        -static
        $<$<CONFIG:Release>:
            -s
            -Wl,--gc-sections
        >
    )
endfunction()

target_setup(oop_01_interface)
target_setup(mth_01_half)
target_setup(mth_02_vec)
target_setup(mth_03_mat)
target_setup(mth_04_quat)
target_setup(mth_05_colour)
target_setup(mth_06_dual_quat)
target_setup(utl_01_fixed_vector)
target_setup(utl_02_fixed_string)
target_setup(utl_03_fixed_function)
target_setup(utl_04_intrusive_ptr)
target_setup(utl_05_fixed_list)
target_setup(utl_06_fixed_forward_list)
target_setup(utl_07_fixed_unordered_set)
target_setup(utl_08_fixed_unordered_map)
target_setup(utl_09_fixed_set)
target_setup(utl_10_fixed_map)
target_setup(utl_12_intrusive_list)
target_setup(utl_13_intrusive_forward_list)
target_setup(utl_14_intrusive_set)
target_setup(utl_15_intrusive_map)
target_setup(utl_16_fixed_unordered_multiset)
target_setup(utl_17_fixed_unordered_multimap)
target_setup(utl_18_intrusive_unordered_set)
target_setup(utl_19_intrusive_unordered_map)
target_setup(utl_20_safe_ptr)
