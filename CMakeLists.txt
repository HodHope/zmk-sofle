# Custom code shipped with this config (loaded as a Zephyr module).
if(CONFIG_ZMK_BT_PROFILE_LED)
  zephyr_library()
  zephyr_library_sources(src/bt_profile_led.c)
endif()
