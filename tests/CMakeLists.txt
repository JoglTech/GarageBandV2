# One small QtTest executable per test class.
function(gb_add_test name)
    qt_add_executable(${name} ${name}.cpp TestUtils.h)
    target_link_libraries(${name} PRIVATE gbcore Qt6::Test)
    gb_set_project_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
    # Tests must not need an audio device or a display.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

gb_add_test(tst_timegrid)
gb_add_test(tst_regionops)
gb_add_test(tst_wavfile)
gb_add_test(tst_resampler)
gb_add_test(tst_renderer)
gb_add_test(tst_dsp)
gb_add_test(tst_commands)
gb_add_test(tst_serializer)
gb_add_test(tst_exporter)

# The exporter test decodes the compressed files again to verify them.
if(GBFFmpeg_FOUND)
    target_link_libraries(tst_exporter PRIVATE GB::FFmpeg)
    target_compile_definitions(tst_exporter PRIVATE GB_HAVE_FFMPEG)
endif()
