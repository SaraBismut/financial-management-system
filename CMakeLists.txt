cmake_minimum_required(VERSION 3.10)

project(FinancialAnalysisProject CXX)

# --- START CHANGE 1 ---
# Set CMake policies to suppress warnings and ensure modern behavior
#cmake_policy(SET CMP0167 NEW) # Suppress FindBoost module removed warning
# --- END CHANGE 1 ---

if (MSVC)
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MD")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

FetchContent_MakeAvailable(nlohmann_json)

# --- הוספה עבור Boost.Math ---
# מציאת Boost.Math (תקשור אוטומטית עם vcpkg אם מותקן כראוי)
# COMPONENTS math מציין שאנחנו צריכים את מודול ה-math של Boost.
# --- START CHANGE 2 ---
find_package(Boost 1.70 CONFIG COMPONENTS math REQUIRED) # שינוי: הוספת CONFIG
# --- END CHANGE 2 ---
#vcpkg_find_package(Boost COMPONENTS math REQUIRED)

if (Boost_FOUND)
    message(STATUS "Boost found: ${Boost_LIBRARIES}")
    # Boost_INCLUDE_DIRS ו-Boost_LIBRARIES יוגדרו אוטומטית.
    # אין צורך להוסיף include_directories עבור Boost באופן מפורש אם Boost_INCLUDE_DIRS זמין.
    # אם יש בעיות, ניתן להוסיף: include_directories(${Boost_INCLUDE_DIRS})
    
    # *** חזרה: הוסף שורה זו בחזרה ***
    include_directories(${Boost_INCLUDE_DIRS})
    # ********************************

else()
    message(FATAL_ERROR "Boost.Math not found. Please ensure Boost is installed and configured correctly (e.g., via vcpkg install boost-math).")
endif()
# --- סוף הוספה עבור Boost.Math ---


set(PYTHON_INCLUDE_DIR "C:/Users/sara bismut/AppData/Local/Programs/Python/Python312/include")
set(PYTHON_LIBRARY "C:/Users/sara bismut/AppData/Local/Programs/Python/Python312/libs/python312.lib")
set(NUMPY_INCLUDE_DIR "C:/Users/sara bismut/AppData/Local/Programs/Python/Python312/Lib/site-packages/numpy/_core/include")
set(MYSQL_SERVER_ROOT "C:/Program Files/MySQL/MySQL Server 8.0")

if(EXISTS "${PYTHON_INCLUDE_DIR}")
    include_directories("${PYTHON_INCLUDE_DIR}")
else()
    message(WARNING "Python include directory not found: ${PYTHON_INCLUDE_DIR}. If you are not using Python, you can remove this variable.")
endif()

if(EXISTS "${NUMPY_INCLUDE_DIR}")
    include_directories("${NUMPY_INCLUDE_DIR}")
else()
    message(WARNING "NumPy include directory not found: ${NUMPY_INCLUDE_DIR}. If you are not using NumPy, you can remove this variable.")
endif()

if(EXISTS "${MYSQL_SERVER_ROOT}/include")
    include_directories("${MYSQL_SERVER_ROOT}/include")
else()
    message(FATAL_ERROR "MySQL Server include directory not found: ${MYSQL_SERVER_ROOT}/include. Please check MYSQL_SERVER_ROOT.")
endif()

include_directories("${CMAKE_SOURCE_DIR}/include")

# קווים אלה היו כפולים וניתן להסירם (כפי שצוין בהערות המקוריות)
# include_directories(${PYTHON_INCLUDE_DIR})
# include_directories(${NUMPY_INCLUDE_DIR})
# include_directories("C:/Program Files/MySQL/MySQL Server 8.0/include")
# include_directories("${CMAKE_SOURCE_DIR}/include")

# אם אתה משתמש רק ב-C API, בלוקים אלה הקשורים למחבר C++ צריכים להישאר מוערים או להימחק.
#set(MYSQL_CONNECTOR_ROOT "C:/Program Files/MySQL/mysql-connector-c++-8.0.33-winx64")
#include_directories("${MYSQL_CONNECTOR_ROOT}/include")
#include_directories("${MYSQL_CONNECTOR_ROOT}/include/jdbc")
#link_directories("${MYSQL_CONNECTOR_ROOT}/lib64/vs14")


# הגדרת קבצי המקור של הפרויקט
set(SOURCES
    clustering.cpp
    customers_loader.cpp
    products_loader.cpp
    expenses_loader.cpp
    sales_loader.cpp
    transactions_loader.cpp
    DatabaseUtils.cpp
    database1.cpp
    database2.cpp
    db_config.cpp
    DescriptiveStatistics.cpp
    expenses_loader.cpp
    main.cpp
    products_loader.cpp
    sales_loader.cpp
    transactions_loader.cpp
    # Analysis.cpp # זה כרגע מוערך כהערה, אם אתה רוצה לכלול אותו, הסר את התג
    Utils.cpp
    HypothesisTesting.cpp
    regression.cpp
    TimeSeries.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})

# --- קישור Boost.Math לפרויקט ---
#target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json ${Boost_LIBRARIES})
target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json Boost::math)
# --- סוף קישור Boost.Math ---

target_include_directories(${PROJECT_NAME} PRIVATE "C:\\Users\\sara bismut\\Desktop\\cpp-project-2\\sa\\eigen-3.4.0")


find_library(MYSQLCLIENT_LIBRARY NAMES mysqlclient PATHS
    "${MYSQL_SERVER_ROOT}/lib"
    "${MYSQL_SERVER_ROOT}/lib/debug"
    NO_DEFAULT_PATH)

if(MYSQLCLIENT_LIBRARY)
    message(STATUS "Found MySQL Client Library (C API): ${MYSQLCLIENT_LIBRARY}")
    target_link_libraries(${PROJECT_NAME} PRIVATE ${MYSQLCLIENT_LIBRARY})
else()
    message(FATAL_ERROR "MySQL Client Library (libmysql.lib) not found. Please check your MySQL Server installation path (${MYSQL_SERVER_ROOT}/lib).")
endif()

# find_library(MYSQLCPPCONN_LIBRARY NAMES mysqlcppconn PATHS
#    "${MYSQL_CONNECTOR_ROOT}/lib64/vs14"
#    "${MYSQL_CONNECTOR_ROOT}/lib64/vs14/debug"
#    NO_DEFAULT_PATH)

# if(MYSQLCPPCONN_LIBRARY)
#    message(STATUS "Found MySQL C++ Connector Library: ${MYSQLCPPCONN_LIBRARY}")
#    target_link_libraries(${PROJECT_NAME} PRIVATE ${MYSQLCPPCONN_LIBRARY})
# else()
#    message(FATAL_ERROR "MySQL C++ Connector Library (mysqlcppconn.lib) not found. Please check your connector installation path (${MYSQL_CONNECTOR_ROOT}).")
# endif()


if (PYTHON_LIBRARY AND EXISTS "${PYTHON_LIBRARY}")
    message(STATUS "Found Python Library: ${PYTHON_LIBRARY}")
    target_link_libraries(${PROJECT_NAME} PRIVATE ${PYTHON_LIBRARY})
else()
    if (PYTHON_LIBRARY)
        message(WARNING "Python Library not found or path incorrect: ${PYTHON_LIBRARY}. If you are not using Python in C++, you can ignore this warning.")
    endif()
endif()