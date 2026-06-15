#include <stdio.h>
#include "stm32g0xx_hal.h"
#include "storage.h"

static uint32_t address = STORAGE_START;
storage_val_t storage_val;

void update_storage(void)
{
	/* read storage serial key */
	uint64_t serial_ret = read_storage(SERIAL);
	uint32_t u_serial_l = (serial_ret) & 0xFFFFFFFF;
	snprintf(storage_val.serial, sizeof(storage_val.serial), "%08x", (unsigned int) u_serial_l);

	/* read storage mac key */
	uint64_t mac_ret = read_storage(MAC);
	uint32_t u_mac_h = (mac_ret >> 32) & 0xFFFFFFFF;
	uint32_t u_mac_l = mac_ret & 0xFFFFFFFF;
	snprintf(storage_val.mac, sizeof(storage_val.mac), "%08x%08x", (unsigned int) u_mac_h, (unsigned int) u_mac_l);

	/* read storage abp key */
	uint64_t abp_h_ret = read_storage(ABP_KEY_H);
	uint64_t abp_l_ret = read_storage(ABP_KEY_L);
	uint32_t u_key_hh = (abp_h_ret >> 32) & 0xFFFFFFFF;
	uint32_t u_key_hl = abp_h_ret & 0xFFFFFFFF;
	uint32_t u_key_lh = (abp_l_ret >> 32) & 0xFFFFFFFF;
	uint32_t u_key_ll = abp_l_ret & 0xFFFFFFFF;
	snprintf(storage_val.abp_key, sizeof(storage_val.abp_key), "%08x%08x%08x%08x", (unsigned int) u_key_hh, (unsigned int) u_key_hl, (unsigned int) u_key_lh, (unsigned int) u_key_ll);
}


void write_storage(enum setorage_key key, uint64_t value)
{
	address = STORAGE_START;
	/* if the storage flash is full, it should be erase all storage to rewritten to start address */
	if (*(__IO uint32_t*) (STORAGE_END - 4) != 0xFFFFFFFF) {
		erase_storage();
	}

	while (*(__IO uint32_t*) (address) != 0xFFFFFFFF) {
		address += 8;
	}

	HAL_FLASH_Unlock();
	printf("write storage flash address %08x\r\n", (unsigned int)address);
	switch(key) {
	case SERIAL:
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, value);
		address += 8;
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, 0x0);
		address += 8;
		break;
	case MAC:
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, value);
		address += 8;
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, 0x0);
		address += 8;
		break;
	case ABP_KEY_H:
	case ABP_KEY_L:
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address, value);
		address += 8;
		break;
	default:
		break;
	}
	HAL_FLASH_Lock();
	update_storage();
}

uint64_t read_storage(enum setorage_key key)
{
	address = STORAGE_START;
	/* move to last written NVS address  */
	while (*(__IO uint32_t*) (address) != 0xFFFFFFFF) {
		address += 8;
	}
	/* return search key value by last position */
	switch(key) {
	case SERIAL:
		while (address > STORAGE_START) {
			if (*(__IO uint32_t*) (address - 16) != 0x0 && *(__IO uint32_t*) (address - 12) == 0x0 &&
				*(__IO uint32_t*) (address - 8) == 0x0 && *(__IO uint32_t*) (address - 4) == 0x0) {
				return ((*(__IO uint64_t*) (address - 12) << 32) & 0xFFFFFFFF) + (*(__IO uint64_t*) (address - 16));
			} else {
				address -= 16;
			}
		}
	case MAC:
		while (address > STORAGE_START) {
			if (*(__IO uint32_t*) (address - 16) != 0x0 && *(__IO uint32_t*) (address - 12) != 0x0 &&
				*(__IO uint32_t*) (address - 8) == 0x0 && *(__IO uint32_t*) (address - 4) == 0x0) {
				return ((*(__IO uint64_t*) (address - 12) << 32) & 0xFFFFFFFF) + (*(__IO uint64_t*) (address - 16));
			} else {
				address -= 16;
			}
		}
	case ABP_KEY_H:
		while (address > STORAGE_START) {
			if (*(__IO uint32_t*) (address - 16) != 0x0 && *(__IO uint32_t*) (address - 12) != 0x0 &&
				*(__IO uint32_t*) (address - 8) != 0x0 && *(__IO uint32_t*) (address - 4) != 0x0) {
				return ((*(__IO uint64_t*) (address - 12) << 32) & 0xFFFFFFFF) + (*(__IO uint64_t*) (address - 16));
			} else {
				address -= 16;
			}
		}
	case ABP_KEY_L:
		while (address > STORAGE_START) {
			if (*(__IO uint32_t*) (address - 16) != 0x0 && *(__IO uint32_t*) (address - 12) != 0x0 &&
				*(__IO uint32_t*) (address - 8) != 0x0 && *(__IO uint32_t*) (address - 4) != 0x0) {
				return ((*(__IO uint64_t*) (address - 4) << 32) & 0xFFFFFFFF) + (*(__IO uint64_t*) (address - 8));
			} else {
				address -= 16;
			}
		}
	default:
		break;
	}

	return -1;
}

void erase_storage(void)
{
	FLASH_EraseInitTypeDef f;
	uint32_t PageError = 0;

	address = STORAGE_START;

	HAL_FLASH_Unlock();

	f.TypeErase = FLASH_TYPEERASE_PAGES;
	f.Page = FLASH_PAGE_NB - 2; ;
	f.NbPages = 1;

	HAL_FLASHEx_Erase(&f, &PageError);

	printf("erase %08x, rst=%08x\r\n", (unsigned int) STORAGE_START, (unsigned int) PageError);

	HAL_FLASH_Lock();
}
