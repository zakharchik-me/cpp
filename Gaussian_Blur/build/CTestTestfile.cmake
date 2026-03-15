# CMake generated Testfile for 
# Source directory: /home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me
# Build directory: /home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(blur_test_5 "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/test/smoke_test.sh" "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/src/blur" "5%")
set_tests_properties(blur_test_5 PROPERTIES  WORKING_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/test" _BACKTRACE_TRIPLES "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;20;add_test;/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;0;")
add_test(blur_test_15 "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/test/smoke_test.sh" "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/src/blur" "15%")
set_tests_properties(blur_test_15 PROPERTIES  WORKING_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/test" _BACKTRACE_TRIPLES "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;23;add_test;/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;0;")
add_test(blur_test_30 "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/test/smoke_test.sh" "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/src/blur" "30%")
set_tests_properties(blur_test_30 PROPERTIES  WORKING_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/test" _BACKTRACE_TRIPLES "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;26;add_test;/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;0;")
add_test(blur_test_75 "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/test/smoke_test.sh" "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/src/blur" "75%")
set_tests_properties(blur_test_75 PROPERTIES  WORKING_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/build/test" _BACKTRACE_TRIPLES "/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;29;add_test;/home/daniil/CLionProjects/ITMO_course/cpp25-ha-4-blur-zakharchik-me/CMakeLists.txt;0;")
subdirs("src")
