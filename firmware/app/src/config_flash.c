/*
 * config_flash.c
 *
 * Bloque guardado en CONFIG_FLASH_ADDRESS:
 *
 *   magic | version | size | datos (size bytes, rellenos a 4) | crc32
 *
 * El CRC-32 (polinomio 0xEDB88320) cubre version, size y datos. Al arrancar
 * se acepta el bloque solo si coinciden magic, version, size y CRC.
 *
 * config_flash_save() borra la pagina y la programa: bloquea la CPU varios
 * ms y rompe el ciclo de 1 ms. Por eso task_system la llama solo al salir de
 * SET_UP y si se confirmo algun cambio (excepcion documentada del WCET).
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include <string.h>

#include "config_flash.h"

/********************** macros and definitions *******************************/
#define CONFIG_FLASH_MAGIC		(0x52474F31ul)	/* "RGO1" */
#define CONFIG_FLASH_DATA_MAX	(CONFIG_FLASH_PAGE_SIZE - (4ul * sizeof(uint32_t)))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static uint32_t config_flash_crc32(uint32_t crc, const uint8_t *p_data, uint32_t size);
static uint32_t config_flash_block_crc(uint32_t size, const uint8_t *p_data);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
/* Copia los datos guardados en p_data; false si no hay un bloque valido */
bool config_flash_load(void *p_data, uint32_t size)
{
	const uint32_t *p_word = (const uint32_t *)CONFIG_FLASH_ADDRESS;
	const uint8_t *p_stored = (const uint8_t *)&p_word[3];
	uint32_t padded = (size + 3ul) & ~3ul;
	uint32_t crc_stored;

	if ((NULL == p_data) || (0ul == size) || (CONFIG_FLASH_DATA_MAX < padded))
		return false;

	if ((CONFIG_FLASH_MAGIC != p_word[0]) || (CONFIG_FLASH_VERSION != p_word[1]) || (size != p_word[2]))
		return false;

	memcpy(&crc_stored, &p_stored[padded], sizeof(crc_stored));
	if (crc_stored != config_flash_block_crc(size, p_stored))
		return false;

	memcpy(p_data, p_stored, size);

	return true;
}

/* Borra la pagina y graba el bloque; p_time_us devuelve lo que tardo */
bool config_flash_save(const void *p_data, uint32_t size, uint32_t *p_time_us)
{
	FLASH_EraseInitTypeDef erase;
	uint32_t page_error = 0ul;
	uint32_t padded = (size + 3ul) & ~3ul;
	uint32_t address = CONFIG_FLASH_ADDRESS;
	uint32_t cycles = cycle_counter_get();
	uint32_t word;
	uint32_t i;
	bool b_ok = true;

	if ((NULL == p_data) || (0ul == size) || (CONFIG_FLASH_DATA_MAX < padded))
		return false;

	if (HAL_OK != HAL_FLASH_Unlock())
		return false;

	erase.TypeErase = FLASH_TYPEERASE_PAGES;
	erase.PageAddress = CONFIG_FLASH_ADDRESS;
	erase.NbPages = 1ul;
	if ((HAL_OK != HAL_FLASHEx_Erase(&erase, &page_error)) || (0xFFFFFFFFul != page_error))
		b_ok = false;

	/* Cabecera */
	if ((true == b_ok) && (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, CONFIG_FLASH_MAGIC)))
		b_ok = false;
	address += 4ul;
	if ((true == b_ok) && (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, CONFIG_FLASH_VERSION)))
		b_ok = false;
	address += 4ul;
	if ((true == b_ok) && (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, size)))
		b_ok = false;
	address += 4ul;

	/* Datos, de a palabras de 32 bits (relleno con 0xFF) */
	for (i = 0ul; (true == b_ok) && (i < padded); i += 4ul)
	{
		word = 0xFFFFFFFFul;
		memcpy(&word, &((const uint8_t *)p_data)[i], ((size - i) < 4ul) ? (size - i) : 4ul);
		if (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, word))
			b_ok = false;
		address += 4ul;
	}

	/* CRC */
	if ((true == b_ok) &&
		(HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address,
									 config_flash_block_crc(size, (const uint8_t *)p_data))))
		b_ok = false;

	(void)HAL_FLASH_Lock();

	/* Sin resetear el contador: app.c lo usa para medir cada tarea */
	if (NULL != p_time_us)
		*p_time_us = (cycle_counter_get() - cycles) / (SystemCoreClock / 1000000ul);

	/* Verificacion: lo grabado tiene que poder leerse */
	if (true == b_ok)
		b_ok = (0 == memcmp((const void *)(CONFIG_FLASH_ADDRESS + 12ul), p_data, size));

	return b_ok;
}

/********************** internal functions definition ************************/
static uint32_t config_flash_crc32(uint32_t crc, const uint8_t *p_data, uint32_t size)
{
	uint32_t i;
	uint32_t bit;

	for (i = 0ul; i < size; i++)
	{
		crc ^= p_data[i];
		for (bit = 0ul; bit < 8ul; bit++)
			crc = (0ul != (crc & 1ul)) ? ((crc >> 1) ^ 0xEDB88320ul) : (crc >> 1);
	}

	return crc;
}

/* CRC de version + size + datos rellenos con 0xFF hasta multiplo de 4 */
static uint32_t config_flash_block_crc(uint32_t size, const uint8_t *p_data)
{
	uint32_t header[2] = {CONFIG_FLASH_VERSION, size};
	uint32_t padded = (size + 3ul) & ~3ul;
	uint8_t pad = 0xFFu;
	uint32_t crc = 0xFFFFFFFFul;
	uint32_t i;

	crc = config_flash_crc32(crc, (const uint8_t *)header, sizeof(header));
	crc = config_flash_crc32(crc, p_data, size);
	for (i = size; i < padded; i++)
		crc = config_flash_crc32(crc, &pad, 1ul);

	return ~crc;
}

/********************** end of file ******************************************/
