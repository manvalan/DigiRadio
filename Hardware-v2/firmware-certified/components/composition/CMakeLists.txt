idf_component_register(SRCS "src/app_identity_cache.cpp"
    "src/idf_running_image.cpp"
    INCLUDE_DIRS "include" REQUIRES boot_core PRIV_REQUIRES esp_app_format)
