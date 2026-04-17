idf_component_register(
    SRCS "mouse_jiggler.c" "usb_descriptors.c"
    INCLUDE_DIRS "."
)

# Force linker to include USB descriptor callbacks (TinyUSB weak symbol overrides)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,-u,tud_hid_descriptor_report_cb")
