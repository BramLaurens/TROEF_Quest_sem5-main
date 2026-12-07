::: mermaid

flowchart TB;

subgraph espnow_iomodule hpp
void_setup_esp
end

subgraph LEDS_peter hpp
define_ledstrips -->
define_ledstrip_parameters -->
assign_adafruit --> activating_strips
subgraph void_LED_Setup
activating_strips --> set_brightness
end
subgraph void_LED_Update_all
set_brightness --> modelinfo --> ledstrips
end
end

subgraph MODEL hpp
define_modules -->
calculate_huishouden -->
calculate_complete_netto -->
calculate_accu's -->
calculate_buurtaccu --> totals

modelinfo --> totals

end

subgraph TROEF_Quest_sem5 ino
include --> define_ledstrips
include --> InitCommunication
subgraph void_setup
InitCommunication -->
InitESP-NOW -->
Update_HWconfig -->
mcp.begin_I2C -->
LED_Setup --> void_LED_Setup
LED_Setup -->
LED_Update_all --> void_LED_Update_all
LED_Update_all -->
setup_esp --> void_setup_esp
setup_esp --> void_loop
end

subgraph void_loop
loop --> define_modules
end
end
:::
