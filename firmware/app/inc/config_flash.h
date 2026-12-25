/*
 * config_flash.h
 *
 * Guarda y lee un bloque de configuracion en la ultima pagina de la Flash
 * interna, con numero magico, version, tamano y CRC-32.
 */

#ifndef CONFIG_FLASH_H_
#define CONFIG_FLASH_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

/********************** macros ***********************************************/
/* Ultima pagina de la STM32F103RB (128 KB, paginas de 1 KB). El linker
 * (STM32F103RBTX_FLASH.ld) deja la FLASH en 127 K para no pisarla. */
#define CONFIG_FLASH_ADDRESS	(0x0801FC00ul)
#define CONFIG_FLASH_PAGE_SIZE	(0x400ul)

/* Cambiar si cambia la estructura guardada: invalida lo grabado antes */
#define CONFIG_FLASH_VERSION	(1ul)

/********************** external functions declaration ***********************/
bool config_flash_load(void *p_data, uint32_t size);
bool config_flash_save(const void *p_data, uint32_t size, uint32_t *p_time_us);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* CONFIG_FLASH_H_ */

/********************** end of file ******************************************/
