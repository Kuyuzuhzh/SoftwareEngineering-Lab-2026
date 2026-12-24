add_test([=[CapacityCleanupTest.CleanupDoesNotDeleteOtherOpenOrClosedBookEntries]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_capacity_cleanup_gtest.exe [==[--gtest_filter=CapacityCleanupTest.CleanupDoesNotDeleteOtherOpenOrClosedBookEntries]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CapacityCleanupTest.CleanupDoesNotDeleteOtherOpenOrClosedBookEntries]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_capacity_cleanup_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\capacity_cleanup_gtest.cpp:148]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[CapacityCleanupTest.ReturnsLimitExceededWhenTargetBookHasNoEntry]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_capacity_cleanup_gtest.exe [==[--gtest_filter=CapacityCleanupTest.ReturnsLimitExceededWhenTargetBookHasNoEntry]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CapacityCleanupTest.ReturnsLimitExceededWhenTargetBookHasNoEntry]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_capacity_cleanup_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\capacity_cleanup_gtest.cpp:180]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(ledger_capacity_cleanup_gtest_TESTS [==[CapacityCleanupTest.CleanupDoesNotDeleteOtherOpenOrClosedBookEntries]==] [==[CapacityCleanupTest.ReturnsLimitExceededWhenTargetBookHasNoEntry]==])
