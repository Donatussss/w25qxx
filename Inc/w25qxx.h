/*
 * W25Qxx.h
 *
 *  Created on: Jan 02, 2026
 *      Author: don
 */

#ifndef INC_W25QXX_H_
#define INC_W25QXX_H_

#include <stdint.h>
#include <stddef.h>

#define W25Q_WRITE_ENABLE			0x06
#define W25Q_WRITE_DISABLE			0x04
#define W25Q_READ_MAN_ID			0x90
#define W25Q_RELEASE_POWER_DOWN		0xAB
#define W25Q_READ_DATA				0x03
#define W25Q_FAST_READ				0x0B
#define W25Q_PAGE_PROGRAM			0x02
#define W25Q_SECTOR_ERASE			0x20
#define W25Q_BLOCK_ERASE_32			0x52
#define W25Q_BLOCK_ERASE_64			0xD8
#define W25Q_CHIP_ERASE				0xC7

#define W25Q_READ_STATUS1			0x05
#define W25Q_WRITE_STATUS1			0x01
#define W25Q_READ_STATUS2			0x35
#define W25Q_WRITE_STATUS2			0x31
#define W25Q_READ_STATUS3			0x15
#define W25Q_WRITE_STATUS3			0x11

#define W25Q_ENABLE_RESET			0x66
#define W25Q_RESET					0x99

typedef uint32_t (*spi_get_tick_cb_t)(void);
typedef void (*spi_delay_ms_cb_t)(uint32_t delay_ms);
typedef void (*spi_write_cs_cb_t)(uint8_t value);
typedef int8_t (*spi_write_read_cb_t)(const uint8_t *tx_data, uint32_t tx_len, uint8_t *rx_buf, uint32_t rx_len);
typedef int8_t (*spi_write_cb_t)(const uint8_t *data, uint32_t data_len);
typedef int8_t (*spi_read_cb_t)(uint8_t *dst, uint32_t len);

typedef struct
{
    spi_get_tick_cb_t spi_get_tick_cb;
    spi_delay_ms_cb_t spi_delay_ms_cb;
    spi_write_cs_cb_t spi_write_cs_cb;
    spi_write_read_cb_t spi_write_read_cb;
    spi_write_cb_t spi_write_cb;
    spi_read_cb_t spi_read_cb;
}w25q_device_t;

typedef enum
{
    SPI_NOT_DEFINED = -3,
	SPI_BUSY = -2,
	SPI_NO_DATA = -1,
	SPI_OK,
}spi_err_e_t;


int w25q_reset(w25q_device_t *dev);
int w25q_read_man_id(w25q_device_t *dev, uint8_t *main_id, uint8_t *dev_id);
int w25q_read(w25q_device_t *dev, uint32_t addr, uint8_t *dst, uint32_t data_len);
int w25q_write(w25q_device_t *dev, uint32_t addr, const uint8_t *dst, uint32_t data_len);
int w25q_sector_erase(w25q_device_t *dev, uint32_t addr);
int w25q_chip_erase(w25q_device_t *dev);


#endif /* INC_W25QXX_H_ */
