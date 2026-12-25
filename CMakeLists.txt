cmake_minimum_required(VERSION 3.20)

project(EmployeeOrganisationManagement VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_executable(employee_management
    src/main.cpp
    src/models/Employee.cpp
    src/ds/HashTable.cpp
    src/ds/OrgBinaryTree.cpp
    src/ds/AVLTree.cpp
    src/ds/SinglyLinkedList.cpp
    src/db/DatabaseManager.cpp
    src/service/DirectoryService.cpp
    src/cli/CLIHandler.cpp
)

target_include_directories(employee_management PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)