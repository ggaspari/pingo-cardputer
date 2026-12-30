# PINGO_EMULADOR=1 troca a placa por um roteiro de teclas, para rodar no QEMU (tools/testa_qemu.py)
if(PINGO_EMULADOR)
  set(HAL "hal_emulador.c")
else()
  set(HAL "hal_cardputer.cpp")
endif()
idf_component_register(SRCS "main.c" "app.c" "teclas.c" "tela.c" ${HAL} INCLUDE_DIRS "."
  REQUIRES pt en nvs_flash esp_timer driver m5unified m5gfx)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
