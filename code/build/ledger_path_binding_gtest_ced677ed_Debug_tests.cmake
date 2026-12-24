add_test([=[PathBindingTest.FileDataStoreKeepsBoundRootAfterWorkingDirectoryChanges]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe [==[--gtest_filter=PathBindingTest.FileDataStoreKeepsBoundRootAfterWorkingDirectoryChanges]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[PathBindingTest.FileDataStoreKeepsBoundRootAfterWorkingDirectoryChanges]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\path_binding_gtest.cpp:59]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[PathBindingTest.OpenAndPersistStayInInitialWorkspaceAfterCwdChange]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe [==[--gtest_filter=PathBindingTest.OpenAndPersistStayInInitialWorkspaceAfterCwdChange]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[PathBindingTest.OpenAndPersistStayInInitialWorkspaceAfterCwdChange]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\path_binding_gtest.cpp:82]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[PathBindingTest.SaveAsUsesCapturedWorkspaceRootNotLaterCwd]=]  C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe [==[--gtest_filter=PathBindingTest.SaveAsUsesCapturedWorkspaceRootNotLaterCwd]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[PathBindingTest.SaveAsUsesCapturedWorkspaceRootNotLaterCwd]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build/Debug/ledger_path_binding_gtest.exe]==]
    DEF_SOURCE_LINE [==[C:\Users\31399\Documents\ChatGPT\SE_Experiment\code\tests\path_binding_gtest.cpp:110]==]
    WORKING_DIRECTORY [==[C:/Users/31399/Documents/ChatGPT/SE_Experiment/code/build]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(ledger_path_binding_gtest_TESTS [==[PathBindingTest.FileDataStoreKeepsBoundRootAfterWorkingDirectoryChanges]==] [==[PathBindingTest.OpenAndPersistStayInInitialWorkspaceAfterCwdChange]==] [==[PathBindingTest.SaveAsUsesCapturedWorkspaceRootNotLaterCwd]==])
