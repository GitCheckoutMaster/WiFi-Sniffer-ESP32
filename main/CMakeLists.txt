file(GLOB_RECURSE SOURCES
  "*.c"
  "*/*.c"
  "*/*/*.c"
  "*/*/*/*.c"
)

file (GLOB_RECURSE HEADERS
  "*.h"
  "*/*.h"
  "*/*/*.h"
  "*/*/*/*.h"
)

set(INCLUDE_DIRS ".")

foreach(HEADER ${HEADERS})
  get_filename_component(HEADER_DIR ${HEADER} DIRECTORY)
  list(APPEND INCLUDE_DIRS ${HEADER_DIR})
endforeach()

list(REMOVE_DUPLICATES INCLUDE_DIRS) 

idf_component_register(
  SRCS ${SOURCES}
  INCLUDE_DIRS ${INCLUDE_DIRS}
  REQUIRES esp_wifi
           esp_event
           esp_netif
           esp_timer
           nvs_flash
           freertos
           driver
)

message(STATUS "Discovered sources files: ")
foreach(SRC ${SOURCES})
  message(STATUS " ${SRC}")
endforeach()

message(STATUS "Discovered include directories: ")
foreach(INC ${INCLUDE_DIRS})
  message(STATUS " ${INC}")  
endforeach()

