cmake_minimum_required(VERSION 3.12)
project(SubwayRunner3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(SubwayRunner3D src/main.cpp)

if(TARGET OpenGL::GL)
    target_link_libraries(SubwayRunner3D PRIVATE OpenGL::GL)
else()
    target_link_libraries(SubwayRunner3D PRIVATE ${OPENGL_gl_LIBRARY})
endif()

if(TARGET OpenGL::GLU)
    target_link_libraries(SubwayRunner3D PRIVATE OpenGL::GLU)
elseif(OPENGL_glu_LIBRARY)
    target_link_libraries(SubwayRunner3D PRIVATE ${OPENGL_glu_LIBRARY})
endif()

if(TARGET GLUT::GLUT)
    target_link_libraries(SubwayRunner3D PRIVATE GLUT::GLUT)
else()
    target_include_directories(SubwayRunner3D PRIVATE ${GLUT_INCLUDE_DIRS})
    target_link_libraries(SubwayRunner3D PRIVATE ${GLUT_LIBRARIES})
endif()
