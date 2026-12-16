add_executable(UltraGUIRegressions regressions.cpp)
target_link_libraries(UltraGUIRegressions PRIVATE UltraGUI)

foreach(case IN ITEMS plotter_scroll oscilloscope_buffer selector_entries loadingbar_instances
    animation_clock stacked_animations peak_reduction cache_invalidation button_hover picker_touch)
    add_test(NAME ${case} COMMAND UltraGUIRegressions ${case})
    set_tests_properties(${case} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 10
    )
endforeach()

add_executable(UltraGUIDemoRegressions demo.cpp
    ../testApp/mainwindow.cpp ../testApp/demopages.cpp ../testApp/mainwindow.h ../testApp/mainwindow.ui)
target_include_directories(UltraGUIDemoRegressions PRIVATE ../testApp)
target_link_libraries(UltraGUIDemoRegressions PRIVATE UltraGUI)
add_test(NAME demo_pages COMMAND UltraGUIDemoRegressions)
set_tests_properties(demo_pages PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
