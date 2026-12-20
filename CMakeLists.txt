cmake_minimum_required(VERSION 3.21)
project(CSVReader VERSION 0.1.0 LANGUAGES C)

# Стандарт C23
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Опции сборки
option(BUILD_SHARED_LIBS "Собирать динамическую библиотеку вместо статической" OFF)
option(ENABLE_ASAN "Включить AddressSanitizer и UBSan" OFF)
option(BUILD_EXAMPLES "Собирать примеры использования" ${PROJECT_IS_TOP_LEVEL})

# ==========================================
# Подключение внешних библиотек (FetchContent)
# ==========================================
include(FetchContent)

FetchContent_Declare(
    reflect
    GIT_REPOSITORY https://github.com/sagit117/reflect
    GIT_TAG master
)

FetchContent_Declare(
    arena_allocator
    GIT_REPOSITORY https://github.com/sagit117/arena_allocator
    GIT_TAG master
)

# Сохраняем ваше значение BUILD_EXAMPLES и отключаем сборку примеров у зависимостей
set(_CSVREADER_BUILD_EXAMPLES ${BUILD_EXAMPLES})
set(BUILD_EXAMPLES OFF)

FetchContent_MakeAvailable(reflect arena_allocator)

# Возвращаем ваше значение обратно
set(BUILD_EXAMPLES ${_CSVREADER_BUILD_EXAMPLES})

# ==========================================
# Сборка библиотеки CSVReader
# ==========================================
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_library(${PROJECT_NAME} ${LIB_SOURCES})
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

# Подключение reflect и arena_allocator к CSVReader
# Используем PUBLIC, чтобы заголовки зависимостей были доступны пользователям CSVReader
target_link_libraries(${PROJECT_NAME} 
    PUBLIC 
        reflect::reflect
        arena_allocator::arena_allocator
)

# Настройка путей к заголовкам
target_include_directories(${PROJECT_NAME}
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Настройка флагов компиляции и типов сборки (GCC / Clang / MSVC)
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        $<$<CONFIG:Debug>:/Od /Zi>
        $<$<CONFIG:Release>:/O2>
    )
    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PUBLIC /fsanitize=address)
    endif()
else()
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-O0 -g3>
        $<$<CONFIG:Release>:-O3 -DNDEBUG>
    )
    if(ENABLE_ASAN)
        target_compile_options(${PROJECT_NAME} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer -g)
        target_link_options(${PROJECT_NAME} PUBLIC -fsanitize=address,undefined)
    endif()
endif()

# ==========================================
# Сборка примеров из папки example/
# ==========================================
if(BUILD_EXAMPLES)
    file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS 
        "${CMAKE_CURRENT_SOURCE_DIR}/example/*.c"
    )
    foreach(example_src ${EXAMPLE_SOURCES})
        get_filename_component(example_name ${example_src} NAME_WE)
        add_executable(example_${example_name} ${example_src})
        target_link_libraries(example_${example_name} PRIVATE ${PROJECT_NAME})
    endforeach()
endif()

# ==========================================
# Правила установки (Install & Export)
# ==========================================
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# 1. Установка самой библиотеки CSVReader и зависимых целей
install(TARGETS ${PROJECT_NAME} reflect arena_allocator
    EXPORT ${PROJECT_NAME}Targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 2. Копирование публичных заголовочных файлов CSVReader
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 3. Копирование заголовочных файлов зависимостей (для PUBLIC-линковки)
install(DIRECTORY "${reflect_SOURCE_DIR}/include/"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY "${arena_allocator_SOURCE_DIR}/include/"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 4. Генерация и установка файла с описанием целей (CSVReaderTargets.cmake)
install(EXPORT ${PROJECT_NAME}Targets
    FILE ${PROJECT_NAME}Targets.cmake
    NAMESPACE ${PROJECT_NAME}::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# 5. Генерация файла версии (CSVReaderConfigVersion.cmake)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# 6. Генерация основного конфига (CSVReaderConfig.cmake)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/${PROJECT_NAME}Config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# 7. Установка сгенерированных конфигов
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)
