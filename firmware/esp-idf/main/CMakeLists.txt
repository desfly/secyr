# Keep the approved Web UI in /web as the single source of truth.
# Copy it into the component directory at configure time so ESP-IDF can embed
# the exact same files into flash without maintaining a second checked-in copy.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/web")
configure_file("${CMAKE_CURRENT_LIST_DIR}/../../../web/index.html" "${CMAKE_CURRENT_LIST_DIR}/web/index.html" COPYONLY)
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../../web/app.js" HG_WEB_APP_JS)
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../../web/connectivity-monitor.js" HG_CONNECTIVITY_MONITOR_JS)
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../../web/dashboard-live.js" HG_DASHBOARD_LIVE_JS)
file(WRITE "${CMAKE_CURRENT_LIST_DIR}/web/app.js" "${HG_WEB_APP_JS}\n\n${HG_CONNECTIVITY_MONITOR_JS}\n\n${HG_DASHBOARD_LIVE_JS}\n")
configure_file("${CMAKE_CURRENT_LIST_DIR}/../../../web/app.css" "${CMAKE_CURRENT_LIST_DIR}/web/app.css" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/../../../web/access-session.js" "${CMAKE_CURRENT_LIST_DIR}/web/access-session.js" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/../../../web/factory-reset.js" "${CMAKE_CURRENT_LIST_DIR}/web/factory-reset.js" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/../../../web/bruce.jpg" "${CMAKE_CURRENT_LIST_DIR}/web/bruce.jpg" COPYONLY)

idf_component_register(
    SRCS
        "app_main.cpp"
        "hg_ble_transport.cpp"
        "hg_ble_command_router.cpp"
        "hg_ble_remote_runtime.cpp"
        "hg_ble_remote_nvs.cpp"
        "hg_web_http.cpp"
        "hg_network_http.cpp"
        "hg_lan_http.cpp"
        "hg_cloud_link.cpp"
        "hg_cloud_identity.cpp"
        "hg_cloud_command_verifier.cpp"
        "hg_cloud_trusted_time.cpp"
        "hg_cloud_http.cpp"
        "hg_cloud_nvs.cpp"
        "hg_cloud_trust_nvs.cpp"
        "hg_build_info.cpp"
        "hg_build_http.cpp"
        "hg_i2c_bus.cpp"
        "hg_ads1115.cpp"
        "hg_mcp23017.cpp"
        "hg_ina226.cpp"
        "hg_ds3231.cpp"
        "hg_boiler_nvs.cpp"
        "hg_sd_storage.cpp"
        "hg_w5500.cpp"
        "hg_onewire_runtime.cpp"
        "hg_rs485.cpp"
        "hg_hardware_bootstrap.cpp"
        "hg_telemetry_runtime.cpp"
        "hg_telemetry_session_http.cpp"
        "hg_infrastructure_http.cpp"
        "hg_rgb_diagnostic.cpp"
        "hg_system_http.cpp"
        "hg_service_http.cpp"
        "hg_output_http.cpp"
        "hg_gpio_output_backend.cpp"
        "hg_access_nvs.cpp"
        "hg_access_http.cpp"
        "hg_setup_ap_guard.cpp"
        "hg_commissioning_nvs.cpp"
        "hg_factory_reset.cpp"
        "hg_reset_sequence.cpp"
        "hg_nvs_recovery.cpp"
        "../../src/system_model.cpp"
        "../../src/system_api.cpp"
        "../../src/output_interlock.cpp"
        "../../src/output_command.cpp"
        "../../src/physical_output_runtime.cpp"
        "../../src/access_store.cpp"
        "../../src/hardware_runtime.cpp"
        "../../src/hardware_test.cpp"
        "../../src/commissioning.cpp"
        "../../src/commissioning_state.cpp"
        "../../src/hardware_verification.cpp"
        "../../src/boot_readiness.cpp"
        "../../src/service_readiness.cpp"
        "../../src/hardware_calibration.cpp"
        "../../src/hardware_api.cpp"
        "../../src/infrastructure_status.cpp"
        "../../src/modbus_request.cpp"
    INCLUDE_DIRS
        "."
        "../../include"
    REQUIRES
        app_update
        bt
        device_discovery
        driver
        esp_eth
        esp_event
        esp_http_server
        esp_https_server
        esp_netif
        esp_timer
        esp_wifi
        fatfs
        homeguard_core
        mqtt
        mbedtls
        nvs_flash
        sdmmc
        nvs_config_store
        websocket_telemetry
    EMBED_TXTFILES
        "web/index.html"
        "web/app.css"
        "web/app.js"
        "web/access-session.js"
        "web/factory-reset.js"
    EMBED_FILES
        "web/bruce.jpg"
    WHOLE_ARCHIVE
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_20)

if(DEFINED ENV{GITHUB_SHA})
    set(HG_GIT_REVISION "$ENV{GITHUB_SHA}")
else()
    execute_process(
        COMMAND git rev-parse --short=12 HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/../../.."
        OUTPUT_VARIABLE HG_GIT_REVISION
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(NOT HG_GIT_REVISION)
        set(HG_GIT_REVISION "unknown")
    endif()
endif()

if(DEFINED ENV{GITHUB_RUN_NUMBER})
    set(HG_CI_BUILD_NUMBER "$ENV{GITHUB_RUN_NUMBER}")
else()
    set(HG_CI_BUILD_NUMBER "local")
endif()

string(TIMESTAMP HG_BUILD_TIMESTAMP_UTC "%Y-%m-%dT%H:%M:%SZ" UTC)

target_compile_definitions(
    ${COMPONENT_LIB}
    PRIVATE
        HG_GIT_REVISION="${HG_GIT_REVISION}"
        HG_CI_BUILD_NUMBER="${HG_CI_BUILD_NUMBER}"
        HG_BUILD_TIMESTAMP_UTC="${HG_BUILD_TIMESTAMP_UTC}"
)
