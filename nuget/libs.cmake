# Builds the static libraries of the NuGet package, one for each platform and C runtime.
#   cmake -P nuget/libs.cmake                      all of them
#   cmake -DPLATFORMS="x64;Win32" -P nuget/libs.cmake
# Needs Visual Studio. GENERATOR chooses the version. MEGUI_GLFW_DIR in the environment is a folder with GLFW 3.4, for offline builds.
cmake_minimum_required(VERSION 3.16)
if(NOT PLATFORMS)
  set(PLATFORMS x64 Win32 ARM64)
endif()
if(NOT GENERATOR)
  set(GENERATOR "Visual Studio 17 2022")
endif()
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(ENV{CL} "/MP $ENV{CL}")
set(glfw)
if(DEFINED ENV{MEGUI_GLFW_DIR})
  set(glfw "-DFETCHCONTENT_SOURCE_DIR_GLFW=$ENV{MEGUI_GLFW_DIR}")
endif()

function(run)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE failed)
  if(failed)
    message(FATAL_ERROR "Failed: ${ARGN}")
  endif()
endfunction()

foreach(platform IN LISTS PLATFORMS)
  # Every one is optimized. In a debug project only your own code is slow.
  foreach(pair "md=MultiThreadedDLL" "mdd=MultiThreadedDebugDLL" "mt=MultiThreaded" "mtd=MultiThreadedDebug")
    string(REPLACE "=" ";" pair "${pair}")
    list(GET pair 0 name)
    list(GET pair 1 runtime)
    set(build "${root}/build/nuget/${platform}-${name}")
    run("${CMAKE_COMMAND}" -S "${root}" -B "${build}" -G "${GENERATOR}" -A ${platform} -DMEGUI_EXAMPLES=OFF -DMEGUI_TESTS=OFF
      -DCMAKE_DISABLE_FIND_PACKAGE_glfw3=ON -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DUSE_MSVC_RUNTIME_LIBRARY_DLL=ON
      -DCMAKE_MSVC_RUNTIME_LIBRARY=${runtime} "-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE=${build}/lib" ${glfw})
    run("${CMAKE_COMMAND}" --build "${build}" --config Release --target megui --parallel -- /v:minimal /nologo)
    file(STRINGS "${build}/CMakeCache.txt" ar REGEX "^CMAKE_AR:")
    string(REGEX REPLACE "^[^=]*=" "" ar "${ar}")
    file(MAKE_DIRECTORY "${root}/build/nuget/lib/${platform}")
    run("${ar}" /NOLOGO "/OUT:${root}/build/nuget/lib/${platform}/megui-${name}.lib" "${build}/lib/megui.lib" "${build}/lib/glfw3.lib")
  endforeach()
endforeach()
