# Keep local settings across builds. Seed the default only for a new executable directory.
if(NOT EXISTS "${CONFIG_DESTINATION}")
    file(COPY_FILE "${CONFIG_SOURCE}" "${CONFIG_DESTINATION}")
endif()
