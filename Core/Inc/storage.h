#ifndef __STORAGE_H
#define __STORAGE_H

#define STORAGE_START		(uint32_t)0x0800F000
#define STORAGE_END			(uint32_t)0x08010000
#define PAGE_SIZE			4096

enum setorage_key{
	SERIAL,		// 4 byte
	MAC,		// 8 byte
	ABP_KEY_H,	// 8 byte
	ABP_KEY_L,	// 8 byte
};

typedef struct {
    char serial[9];
    char mac[17];
    char abp_key[33];
} storage_val_t;

extern storage_val_t storage_val;

void update_storage(void);

/**
 * @brief  write flash storage, memory data follow data format
 * @param  key_id
 * 		value
 * @retval none
 */
void write_storage(enum setorage_key key, uint64_t value);

/**
 * @brief  read flash storage, memory data follow data format
 * @param  key_id
 * @retval value
 */
uint64_t read_storage(enum setorage_key key);

/**
 * @brief  erase storage(follow your defined STORAGE address and pages)
 * @param  none
 * @retval none
 */
void erase_storage(void);

#endif /* __STORAGE_H */
