add_test([=[LoadLimitsTest.RejectsOversizedSnapshotBeforeParsing]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe [==[--gtest_filter=LoadLimitsTest.RejectsOversizedSnapshotBeforeParsing]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[LoadLimitsTest.RejectsOversizedSnapshotBeforeParsing]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\load_limits_gtest.cpp:54]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[LoadLimitsTest.LoadsValidSnapshotWithinLimit]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe [==[--gtest_filter=LoadLimitsTest.LoadsValidSnapshotWithinLimit]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[LoadLimitsTest.LoadsValidSnapshotWithinLimit]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\load_limits_gtest.cpp:73]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[LoadLimitsTest.ConvertsMalformedSmallFileToErrorStatus]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe [==[--gtest_filter=LoadLimitsTest.ConvertsMalformedSmallFileToErrorStatus]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[LoadLimitsTest.ConvertsMalformedSmallFileToErrorStatus]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_load_limits_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\load_limits_gtest.cpp:87]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(ledger_load_limits_gtest_TESTS [==[LoadLimitsTest.RejectsOversizedSnapshotBeforeParsing]==] [==[LoadLimitsTest.LoadsValidSnapshotWithinLimit]==] [==[LoadLimitsTest.ConvertsMalformedSmallFileToErrorStatus]==])
