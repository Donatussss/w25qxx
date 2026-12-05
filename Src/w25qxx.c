/*
 * w25qxx.c
 *
 *  Created on: Jan 02, 2026
 *      Author: don
 */

#include "w25qxx.h"

static void select_device(w25q_device_t *dev, uint8_t value)
{
	if (dev->spi_write_cs_cb)
		dev->spi_write_cs_cb(value);
	if (dev->spi_delay_ms_cb)
		dev->spi_delay_ms_cb(1);
}

static int8_t read_status_register(w25q_device_t *dev, uint8_t addr, uint8_t *dst)
{
	int8_t ret;
	if (dev->spi_write_read_cb == NULL)
		return SPI_NOT_DEFINED;

	uint8_t tx[2] = {addr, 0xFF};
	uint8_t rx[2] = {0, 0};

	ret = dev->spi_write_read_cb(tx, 2, rx, 2);
	*dst = rx[1];
	return ret;
}

static int8_t check_status1_bit(w25q_device_t *dev,  uint8_t bit)
{
	uint32_t start_ticks;
	uint8_t status1 = 0;
//	int8_t ret;

	if (dev->spi_get_tick_cb == NULL)
		return SPI_NOT_DEFINED;
	start_ticks = dev->spi_get_tick_cb();
	do{
		read_status_register(dev, W25Q_READ_STATUS1, &status1);
		if (dev->spi_get_tick_cb() - start_ticks >= 100)
			return 0;
//		if (dev->spi_delay_ms_cb)
//			dev->spi_delay_ms_cb(1);
	}while (!(status1 & (1 << bit)));

	return 1;
}

static int write_enable(w25q_device_t *dev)
{
	// Set WEL
	uint8_t temp = W25Q_WRITE_ENABLE;
	int8_t ret;

	select_device(dev, 0);
	if (dev->spi_write_cb == NULL)
		return SPI_NOT_DEFINED;
	ret = dev->spi_write_cb(&temp, 1);
	select_device(dev, 1);
	if (ret == SPI_OK)
	{
		select_device(dev, 0);
		ret = SPI_NO_DATA;
		if (check_status1_bit(dev, 1))
			ret = SPI_OK;
	}
	select_device(dev, 1);
	return ret;
}

/*
 * Polls the BUSY bit until it clears. Returns SPI_BUSY if the chip is still
 * busy after timeout_ms. check_status1_bit() waits for a bit to be set, so it
 * cannot be used here: an idle chip would cost its full 100 ms timeout.
 */
static int8_t wait_ready(w25q_device_t *dev, uint32_t timeout_ms)
{
	uint8_t status1 = 0xFF;
	uint32_t start;

	if (dev->spi_get_tick_cb == NULL)
		return SPI_NOT_DEFINED;
	start = dev->spi_get_tick_cb();
	for (;;)
	{
		if (read_status_register(dev, W25Q_READ_STATUS1, &status1) == SPI_OK &&
			!(status1 & 0x01U))
			return SPI_OK;
		if (dev->spi_get_tick_cb() - start >= timeout_ms)
			return SPI_BUSY;
		if (dev->spi_delay_ms_cb)
			dev->spi_delay_ms_cb(1);
	}
}

static int8_t check_busy(w25q_device_t *dev)
{
	return wait_ready(dev, 10);
}

int w25q_reset(w25q_device_t *dev)
{
	uint8_t reset = W25Q_ENABLE_RESET;
	select_device(dev, 0);
	if (dev->spi_write_cb == NULL)
		return SPI_NOT_DEFINED;
	if (dev->spi_write_cb(&reset, 1))
	{
		select_device(dev, 1);
		return SPI_NO_DATA;
	}
	select_device(dev, 1);
	select_device(dev, 0);
	reset = W25Q_RESET;
	if (dev->spi_write_cb(&reset, 1))
	{
		select_device(dev, 1);
		return SPI_NO_DATA;
	}
	select_device(dev, 1);
	if (dev->spi_delay_ms_cb)
		dev->spi_delay_ms_cb(10);
	return SPI_OK;
}

int w25q_read_man_id(w25q_device_t *dev, uint8_t *man_id, uint8_t *dev_id)
{
	uint8_t temp[] = {W25Q_READ_MAN_ID, 0x00, 0x00, 0x00, 0xFF, 0xFF};
	uint8_t rx[sizeof(temp)];
	int8_t ret;

	*man_id = *dev_id = 0xFF;
	select_device(dev, 0);
	if (dev->spi_write_read_cb == NULL)
		return SPI_NOT_DEFINED;

	ret = dev->spi_write_read_cb(temp, sizeof(temp), rx, sizeof(rx));
	select_device(dev, 1);
	if (ret) return ret;
	*man_id = rx[4];
	*dev_id = rx[5];

	return ret;
}

int w25q_read(w25q_device_t *dev, uint32_t addr, uint8_t *dst, uint32_t data_len)
{
	uint8_t temp[] = {W25Q_READ_DATA, (addr >> 16) & 0xff, (addr >> 8) & 0xff, addr & 0xff};
	int8_t ret;

	// check_busy(dev) seems to add a lot of overhead
	// if(check_busy(dev) == SPI_BUSY)
	// 	return SPI_BUSY;

	select_device(dev, 0);
	if (dev->spi_write_cb == NULL)
		return SPI_NOT_DEFINED;

	ret = dev->spi_write_cb(temp, sizeof(temp));
    if (ret) return ret;

    if (dev->spi_read_cb == NULL)
        return SPI_NOT_DEFINED;
    ret = dev->spi_read_cb(dst, data_len);
	select_device(dev, 1);

	return ret;
}

int w25q_write(w25q_device_t *dev, uint32_t addr, const uint8_t *data, uint32_t data_len)
{
	uint8_t temp[] = {W25Q_PAGE_PROGRAM, (addr >> 16) & 0xff, (addr >> 8) & 0xff, addr & 0xff};
	int8_t ret;
    // uint32_t start_ticks;

	ret = check_busy(dev);
	if (ret) return ret;
	ret = write_enable(dev);
	if (ret) return ret;
	select_device(dev, 0);
	ret = dev->spi_write_cb(temp, sizeof(temp));
	if (ret == SPI_OK)
		ret = dev->spi_write_cb(data, data_len);
	select_device(dev, 1);

	/* Page program takes at most 3 ms. */
	if (ret == SPI_OK)
		ret = wait_ready(dev, 50);

	return ret;
}

int w25q_sector_erase(w25q_device_t *dev, uint32_t addr)
{
	uint8_t temp[] = {W25Q_SECTOR_ERASE, (addr >> 16) & 0xff, (addr >> 8) & 0xff, addr & 0xff};
	int8_t ret;

	ret = check_busy(dev);
	if (ret) return ret;
	ret = write_enable(dev);
	if (ret) return ret;
	select_device(dev, 0);
	ret = dev->spi_write_cb(temp, sizeof(temp));
	select_device(dev, 1);
	/* Sector erase takes at most 400 ms. */
	if (ret == SPI_OK)
		ret = wait_ready(dev, 1000);

	return ret;
}

int w25q_chip_erase(w25q_device_t *dev)
{
	uint8_t temp = W25Q_CHIP_ERASE;
	int8_t ret;

	ret = check_busy(dev);
	if (ret) return ret;
	ret = write_enable(dev);
	if (ret) return ret;
	select_device(dev, 0);
	ret = dev->spi_write_cb(&temp, sizeof(temp));
	select_device(dev, 1);

	if (ret == SPI_OK)
	{
		if (dev->spi_delay_ms_cb)
			dev->spi_delay_ms_cb(500);
	}

	return ret;
}
