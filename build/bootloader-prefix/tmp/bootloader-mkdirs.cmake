# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/caua/.espressif/v6.1.1/esp-idf/components/bootloader/subproject"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/tmp"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/src/bootloader-stamp"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/src"
  "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/caua/Documentos/code_projects/block_ads/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
