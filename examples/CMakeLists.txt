# Add executable. Default name is the project name, version 0.1

add_executable(LED_SPI_Demo LED_SPI_Demo.c)

pico_set_program_name(LED_SPI_Demo "LED_SPI_Demo")
pico_set_program_version(LED_SPI_Demo "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(LED_SPI_Demo 1)
pico_enable_stdio_usb(LED_SPI_Demo 0)

# Add the standard library to the build
target_link_libraries(LED_SPI_Demo pico_stdlib)

include_directories("${CMAKE_SOURCE_DIR}/src/include")

target_sources(LED_SPI_Demo PRIVATE ${CMAKE_SOURCE_DIR}/src/LED_SPI.c)

# Add any user requested libraries
target_link_libraries(LED_SPI_Demo hardware_spi)

pico_add_extra_outputs(LED_SPI_Demo)