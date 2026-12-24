# Added conditionally from the package root (LIBWHENCE_PLATFORM).
# Contributes sources and unit tests to the package target only: the target,
# its file sets and all properties are owned by the package root.
target_sources(libwhence PRIVATE platform.cpp)
libwhence_add_unit_test(platform.test.cpp)
