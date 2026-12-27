# Builds and installs the sensor gateway.
cmake_minimum_required(VERSION 3.20)
project(gateway VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)                # GNU extensions stay on
include(GNUInstallDirs)
find_package(Threads REQUIRED)

# [targets]
set(programs acqd logd netd gwctl)
foreach(p IN LISTS programs)
  add_executable(${p} ${p}.c)
  target_compile_options(${p} PRIVATE -Wall -Wextra)
  target_link_libraries(${p} PRIVATE Threads::Threads rt)
endforeach()
install(TARGETS ${programs} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
# [/targets]

# [units]
set(SYSTEMD_UNIT_DIR lib/systemd/system CACHE STRING "Where units go")
foreach(u acqd logd netd)
  file(READ gateway-${u}.service text)          # names /usr/local/bin
  string(REPLACE /usr/local/bin ${CMAKE_INSTALL_FULL_BINDIR} text "${text}")
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/gateway-${u}.service "${text}")
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/gateway-${u}.service
          DESTINATION ${SYSTEMD_UNIT_DIR})
endforeach()
install(FILES gateway.sysusers DESTINATION lib/sysusers.d RENAME gateway.conf)
# [/units]
