# CMake generated Testfile for 
# Source directory: E:/MatchingEngine
# Build directory: E:/MatchingEngine/build-bench
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test("test_orderbook_submit" "E:/MatchingEngine/build-bench/test_orderbook_submit.exe")
set_tests_properties("test_orderbook_submit" PROPERTIES  _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;36;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_orderbook_cancel" "E:/MatchingEngine/build-bench/test_orderbook_cancel.exe")
set_tests_properties("test_orderbook_cancel" PROPERTIES  _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;42;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_orderbook_modify" "E:/MatchingEngine/build-bench/test_orderbook_modify.exe")
set_tests_properties("test_orderbook_modify" PROPERTIES  _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;48;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_input" "E:/MatchingEngine/build-bench/test_input.exe")
set_tests_properties("test_input" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;53;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_submit" "E:/MatchingEngine/build-bench/test_submit.exe")
set_tests_properties("test_submit" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;63;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_GTC" "E:/MatchingEngine/build-bench/test_GTC.exe")
set_tests_properties("test_GTC" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;73;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_FOK" "E:/MatchingEngine/build-bench/test_FOK.exe")
set_tests_properties("test_FOK" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;82;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_engine" "E:/MatchingEngine/build-bench/test_engine.exe")
set_tests_properties("test_engine" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test/e2e" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;92;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
add_test("test_cancel" "E:/MatchingEngine/build-bench/test_cancel.exe")
set_tests_properties("test_cancel" PROPERTIES  WORKING_DIRECTORY "E:/MatchingEngine/test" _BACKTRACE_TRIPLES "E:/MatchingEngine/CMakeLists.txt;102;add_test;E:/MatchingEngine/CMakeLists.txt;0;")
subdirs("benchmark")
subdirs("bench")
