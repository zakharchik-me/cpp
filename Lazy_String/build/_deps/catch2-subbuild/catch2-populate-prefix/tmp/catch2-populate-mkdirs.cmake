# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-src"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-build"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/tmp"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/src"
  "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/daniil/CLionProjects/ITMO_course/cpp24-ha-6-lazy-str-zakharchik-me/build/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
