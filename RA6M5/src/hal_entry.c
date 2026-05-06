#include "hal_data.h"
#include <string.h>
#include <stdio.h>

#if (1 == BSP_MULTICORE_PROJECT) && BSP_TZ_SECURE_BUILD
bsp_ipc_semaphore_handle_t g_core_start_semaphore =
{
    .semaphore_num = 0
};
#endif


void score(double * input, double * output) {
    double var0[4];
    if (input[3] <= 0.03480000048875809) {
        if (input[2] <= 0.015099999960511923) {
            if (input[1] <= 62.385000228881836) {
                memcpy(var0, (double[]){0.986763732627399, 0.004632693580410324, 0.005956320317670417, 0.0026472534745201853}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){1.0, 0.0, 0.0, 0.0}, 4 * sizeof(double));
            }
        } else {
            if (input[1] <= 59.435001373291016) {
                memcpy(var0, (double[]){1.0, 0.0, 0.0, 0.0}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.0, 0.0, 1.0}, 4 * sizeof(double));
            }
        }
    } else {
        if (input[3] <= 0.0981999970972538) {
            if (input[4] <= 2.2450000047683716) {
                memcpy(var0, (double[]){0.37142857142857144, 0.5714285714285714, 0.0, 0.05714285714285714}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.9990627928772259, 0.0, 0.0009372071227741331}, 4 * sizeof(double));
            }
        } else {
            if (input[2] <= 1.0594000220298767) {
                memcpy(var0, (double[]){0.0, 0.0, 0.9791183294663574, 0.02088167053364269}, 4 * sizeof(double));
            } else {
                memcpy(var0, (double[]){0.0, 0.0, 0.0, 1.0}, 4 * sizeof(double));
            }
        }
    }
    memcpy(output, var0, 4 * sizeof(double));
}


void SCI3_UART_Init(void) {
    /* B1 – Tắt Module Stop SCI3 */
    R_MSTP->MSTPCRB_b.MSTPB28 = 0;

    /* B2 – Mở khóa PFS */
    R_PMISC->PWPR_b.B0WI  = 0;
    R_PMISC->PWPR_b.PFSWE = 1;

    /* B3 – P706 = RXD3_B */
    R_PFS->PORT[7].PIN[6].PmnPFS_b.PSEL = 0x05;
    R_PFS->PORT[7].PIN[6].PmnPFS_b.PMR  = 1;

    /* B4 – P707 = TXD3_B */
    R_PFS->PORT[7].PIN[7].PmnPFS_b.PSEL = 0x05;
    R_PFS->PORT[7].PIN[7].PmnPFS_b.PMR  = 1;

    /* B5 – Khóa lại PFS */
    R_PMISC->PWPR_b.PFSWE = 0;
    R_PMISC->PWPR_b.B0WI  = 1;

    /* B6 – Tắt TX/RX trước khi config */
    R_SCI3->SCR = 0x00;

    /* B7 – 8N1, async, PCLK */
    R_SCI3->SMR  = 0x00;  // CM=0, CHR=0, PE=0, STOP=0
    R_SCI3->SCMR = 0xF2;  // CHR1=1 → 8-bit data
    R_SCI3->SEMR = 0x40;  // BGDM=1, ABCS=1

    /* B8 – BRR=25 → 115200 baud @ PCLKA 48MHz */
    // BRR = 100,000,000 / (16 × 115200) - 1 ≈ 25
    R_SCI3->BRR = 53;

    /* B9 – Bật TX + RX */
    R_SCI3->SCR = 0x30;  // TE=1, RE=1, CKE=00
}

void SCI3_UART_Transmit(uint8_t data) {
    /* Chờ cho đến khi thanh ghi TDR trống (cờ TDRE = 1) */
    while (R_SCI3->SSR_b.TDRE == 0);

    /* Ghi dữ liệu vào thanh ghi truyền */
    R_SCI3->TDR = data;
}


void SCI3_UART_SendString(const char *str) {
    while (*str != '\0') {
        SCI3_UART_Transmit((uint8_t)(*str));
        str++;
    }
}
/* TODO: Enable if you want to open I2C bus */
void g_comms_i2c_bus0_quick_setup(void);

/* Quick setup for g_comms_i2c_bus0. */
void g_comms_i2c_bus0_quick_setup(void)
{
	fsp_err_t err;
	i2c_master_instance_t * p_driver_instance = (i2c_master_instance_t *) g_comms_i2c_bus0_extended_cfg.p_driver_instance;

	/* Open I2C driver, this must be done before calling any COMMS API */
	err = p_driver_instance->p_api->open(p_driver_instance->p_ctrl, p_driver_instance->p_cfg);
	assert(FSP_SUCCESS == err);

#if BSP_CFG_RTOS
	/* Create a semaphore for blocking if a semaphore is not NULL */
	if (NULL != g_comms_i2c_bus0_extended_cfg.p_blocking_semaphore)
	{
#if BSP_CFG_RTOS == 1 // AzureOS
		tx_semaphore_create(g_comms_i2c_bus0_extended_cfg.p_blocking_semaphore->p_semaphore_handle,
							g_comms_i2c_bus0_extended_cfg.p_blocking_semaphore->p_semaphore_name,
							(ULONG) 0);
#elif BSP_CFG_RTOS == 2 // FreeRTOS
		*(g_comms_i2c_bus0_extended_cfg.p_blocking_semaphore->p_semaphore_handle)
			= xSemaphoreCreateCountingStatic((UBaseType_t) 1, (UBaseType_t) 0, g_comms_i2c_bus0_extended_cfg.p_blocking_semaphore->p_semaphore_memory);
#endif
	}

	/* Create a recursive mutex for bus lock if a recursive mutex is not NULL */
	if (NULL != g_comms_i2c_bus0_extended_cfg.p_bus_recursive_mutex)
	{
#if BSP_CFG_RTOS == 1 // AzureOS
		tx_mutex_create(g_comms_i2c_bus0_extended_cfg.p_bus_recursive_mutex->p_mutex_handle,
						g_comms_i2c_bus0_extended_cfg.p_bus_recursive_mutex->p_mutex_name,
						TX_INHERIT);
#elif BSP_CFG_RTOS == 2 // FreeRTOS
		*(g_comms_i2c_bus0_extended_cfg.p_bus_recursive_mutex->p_mutex_handle)
			= xSemaphoreCreateRecursiveMutexStatic(g_comms_i2c_bus0_extended_cfg.p_bus_recursive_mutex->p_mutex_memory);
#endif
	}
#endif
}


/* TODO: Enable if you want to open HS300X */
#define G_HS300X_SENSOR0_NON_BLOCKING (1)

#if G_HS300X_SENSOR0_NON_BLOCKING
volatile bool g_hs300x_completed = false;
#endif

#if RM_HS300X_CFG_PROGRAMMING_MODE
uint32_t g_hs300x_sensor_id;
#endif

/* TODO: Enable if you want to use a callback */
#define G_HS300X_SENSOR0_CALLBACK_ENABLE (1)
#if G_HS300X_SENSOR0_CALLBACK_ENABLE
void hs300x_callback(rm_hs300x_callback_args_t * p_args)
{
#if G_HS300X_SENSOR0_NON_BLOCKING
	if (RM_HS300X_EVENT_SUCCESS == p_args->event)
	{
		g_hs300x_completed = true;
	}
#else
	FSP_PARAMETER_NOT_USED(p_args);
#endif
}
#endif

/* Quick setup for g_hs300x_sensor0.
 * - g_comms_i2c_bus0 must be setup before calling this function
 *     (See Developer Assistance -> g_hs300x_sensor0 -> g_comms_i2c_device0 -> g_comms_i2c_bus0 -> Quick Setup).
 */
void g_hs300x_sensor0_quick_setup(void);

/* Quick setup for g_hs300x_sensor0. */
void g_hs300x_sensor0_quick_setup(void)
{
	fsp_err_t err;

	/* Open HS300X sensor instance, this must be done before calling any HS300X API */
	err = g_hs300x_sensor0.p_api->open(g_hs300x_sensor0.p_ctrl, g_hs300x_sensor0.p_cfg);
	assert(FSP_SUCCESS == err);

#if RM_HS300X_CFG_PROGRAMMING_MODE
	/* Enter the programming mode. This must be called within 10ms after applying power. */
	err = g_hs300x_sensor0.p_api->programmingModeEnter(g_hs300x_sensor0.p_ctrl);
	assert(FSP_SUCCESS == err);

#if G_HS300X_SENSOR0_NON_BLOCKING
	while (!g_hs300x_completed)
	{
		;
	}
	g_hs300x_completed = false;
#endif

	/* Delay 120us. Entering the programming mode takes 120us. */
	R_BSP_SoftwareDelay(120, BSP_DELAY_UNITS_MICROSECONDS);

	/* Get the sensor ID */
	err = g_hs300x_sensor0.p_api->sensorIdGet(g_hs300x_sensor0.p_ctrl, (uint32_t *)&g_hs300x_sensor_id);
	assert(FSP_SUCCESS == err);

	/* Change the humidity resolution to 8 bit */
	err = g_hs300x_sensor0.p_api->resolutionChange(g_hs300x_sensor0.p_ctrl, RM_HS300X_HUMIDITY_DATA, RM_HS300X_RESOLUTION_8BIT);
	assert(FSP_SUCCESS == err);

#if G_HS300X_SENSOR0_NON_BLOCKING
	while (!g_hs300x_completed)
	{
		;
	}
	g_hs300x_completed = false;
#endif

	/* Delay 14ms. Failure to comply with these times may result in data corruption and introduce errors in sensor measurements. */
	R_BSP_SoftwareDelay(14, BSP_DELAY_UNITS_MILLISECONDS);

	/* Change the temperature resolution to 8 bit */
	err = g_hs300x_sensor0.p_api->resolutionChange(g_hs300x_sensor0.p_ctrl, RM_HS300X_TEMPERATURE_DATA, RM_HS300X_RESOLUTION_8BIT);
	assert(FSP_SUCCESS == err);

#if G_HS300X_SENSOR0_NON_BLOCKING
	while (!g_hs300x_completed)
	{
		;
	}
	g_hs300x_completed = false;
#endif

	/* Delay 14ms. Failure to comply with these times may result in data corruption and introduce errors in sensor measurements. */
	R_BSP_SoftwareDelay(14, BSP_DELAY_UNITS_MILLISECONDS);

	/* Exit the programming mode */
	err = g_hs300x_sensor0.p_api->programmingModeExit(g_hs300x_sensor0.p_ctrl);
	assert(FSP_SUCCESS == err);

#if G_HS300X_SENSOR0_NON_BLOCKING
	while (!g_hs300x_completed)
	{
		;
	}
	g_hs300x_completed = false;
#endif
#endif
}



/* Quick getting humidity and temperature values for g_hs300x_sensor0.
 * - g_hs300x_sensor0 must be setup before calling this function.
 */
void g_hs300x_sensor0_quick_getting_humidity_and_temperature(rm_hs300x_data_t * p_data);

/* Quick getting humidity and temperature for g_hs300x_sensor0. */
void g_hs300x_sensor0_quick_getting_humidity_and_temperature(rm_hs300x_data_t * p_data)
{
	fsp_err_t            err;
	rm_hs300x_raw_data_t hs300x_raw_data;
	bool is_valid_data = false;

	/* Start the measurement */
	err = g_hs300x_sensor0.p_api->measurementStart(g_hs300x_sensor0.p_ctrl);
	assert(FSP_SUCCESS == err);
#if G_HS300X_SENSOR0_NON_BLOCKING
	while (!g_hs300x_completed)
	{
		;
	}
	g_hs300x_completed = false;
#endif
	R_BSP_SoftwareDelay(50, BSP_DELAY_UNITS_MILLISECONDS);
	do
	{
		/* Read ADC data from HS300X sensor */
		err = g_hs300x_sensor0.p_api->read(g_hs300x_sensor0.p_ctrl, &hs300x_raw_data);
		assert(FSP_SUCCESS == err);
#if G_HS300X_SENSOR0_NON_BLOCKING
		while (!g_hs300x_completed)
		{
			;
		}
		g_hs300x_completed = false;
#endif

		/* Calculate humidity and temperature values from ADC data */
		err = g_hs300x_sensor0.p_api->dataCalculate(g_hs300x_sensor0.p_ctrl, &hs300x_raw_data, p_data);
		if (FSP_SUCCESS == err)
		{
			is_valid_data = true;
		}
		else if (FSP_ERR_SENSOR_INVALID_DATA == err)
		{
			is_valid_data = false;
		}
		else
		{
			assert(false);
		}
	}
	while (false == is_valid_data);
}


/* TODO: Enable if you want to open ZMOD4XXX */
#define G_ZMOD4XXX_SENSOR0_NON_BLOCKING (1)
#define G_ZMOD4XXX_SENSOR0_IRQ_ENABLE   (1)

#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
volatile bool g_zmod4xxx_i2c_completed = false;
volatile rm_zmod4xxx_event_t g_zmod4xxx_i2c_callback_event;
#endif
#if G_ZMOD4XXX_SENSOR0_IRQ_ENABLE
volatile bool g_zmod4xxx_irq_completed = false;
#endif

/* TODO: Enable if you want to use a I2C callback */
#define G_ZMOD4XXX_SENSOR0_I2C_CALLBACK_ENABLE (1)
#if G_ZMOD4XXX_SENSOR0_I2C_CALLBACK_ENABLE
void zmod4xxx_comms_i2c_callback(rm_zmod4xxx_callback_args_t * p_args)
{
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
	g_zmod4xxx_i2c_callback_event = p_args->event;

	if (RM_ZMOD4XXX_EVENT_ERROR != p_args->event)
	{
		g_zmod4xxx_i2c_completed = true;
	}
#else
	FSP_PARAMETER_NOT_USED(p_args);
#endif
}
#endif

/* TODO: Enable if you want to use a IRQ callback */
#define G_ZMOD4XXX_SENSOR0_IRQ_CALLBACK_ENABLE (1)
#if G_ZMOD4XXX_SENSOR0_IRQ_CALLBACK_ENABLE
void zmod4xxx_irq_callback(rm_zmod4xxx_callback_args_t * p_args)
{
#if G_ZMOD4XXX_SENSOR0_IRQ_ENABLE
	if (RM_ZMOD4XXX_EVENT_MEASUREMENT_COMPLETE == p_args->event)
	{
		g_zmod4xxx_irq_completed = true;
	}
#else
	FSP_PARAMETER_NOT_USED(p_args);
#endif
}
#endif

/* Delay */
#define G_ZMOD4XXX_SENSOR0_DELAY_50     (50)
#define G_ZMOD4XXX_SENSOR0_DELAY_5475   (5475)
#define G_ZMOD4XXX_SENSOR0_DELAY_1990   (1990)
#define G_ZMOD4XXX_SENSOR0_DELAY_1010   (1010)
#define G_ZMOD4XXX_SENSOR0_DELAY_90000  (90000)
#define G_ZMOD4XXX_SENSOR0_DELAY_1500   (1500)
#define G_ZMOD4XXX_SENSOR0_DELAY_2000   (2000)
#define G_ZMOD4XXX_SENSOR0_DELAY_3000   (3000)
#define G_ZMOD4XXX_SENSOR0_DELAY_5000   (5000)
#define G_ZMOD4XXX_SENSOR0_DELAY_6000   (6000)
#define G_ZMOD4XXX_SENSOR0_DELAY_MS     (1000)

/* Quick setup for g_zmod4xxx_sensor0.
 * - g_comms_i2c_bus0 must be setup before calling this function
 *     (See Developer Assistance -> g_zmod4xxx_sensor0 -> ZMOD4xxx ***** on rm_zmod4xxx -> g_comms_i2c_device1 -> g_comms_i2c_bus0 -> Quick Setup).
 */
void g_zmod4xxx_sensor0_quick_setup(void);

/* Quick setup for g_zmod4xxx_sensor0. */
void g_zmod4xxx_sensor0_quick_setup(void)
{
	fsp_err_t err;

	/* Open ZMOD4XXX sensor instance, this must be done before calling any ZMOD4XXX API */
	err = g_zmod4xxx_sensor0.p_api->open(g_zmod4xxx_sensor0.p_ctrl, g_zmod4xxx_sensor0.p_cfg);
	assert(FSP_SUCCESS == err);
}


/* Quick getting IAQ 2nd Gen. values for g_zmod4xxx_sensor0.
 * - g_zmod4xxx_sensor0 must be setup before calling this function.
 */
bool g_zmod4xxx_sensor0_quick_getting_iaq_2nd_gen_data(rm_zmod4xxx_iaq_2nd_data_t * p_gas_data, float temperature, float humidity);

/* Quick getting gas data for g_zmod4xxx_sensor0. */
bool g_zmod4xxx_sensor0_quick_getting_iaq_2nd_gen_data(rm_zmod4xxx_iaq_2nd_data_t * p_gas_data, float temperature, float humidity)
{
	fsp_err_t            err;
	rm_zmod4xxx_raw_data_t zmod4xxx_raw_data;
	bool stabilization_complete = false;

	/* Clear callback flags */
#if G_ZMOD4XXX_SENSOR0_IRQ_ENABLE
	g_zmod4xxx_irq_completed = false;
#endif
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
	g_zmod4xxx_i2c_completed = false;
#endif

	/* Start the measurement */
	err = g_zmod4xxx_sensor0.p_api->measurementStart(g_zmod4xxx_sensor0.p_ctrl);
	assert(FSP_SUCCESS == err);
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
	while (!g_zmod4xxx_i2c_completed)
	{
		;
	}
	g_zmod4xxx_i2c_completed = false;
#endif

	/* Delay required time. See Table 3 in the ZMOD4410 Programming Manual. */
#if BSP_CFG_RTOS == 1 // AzureOS
	tx_thread_sleep(G_ZMOD4XXX_SENSOR0_DELAY_3000 * TX_TIMER_TICKS_PER_SECOND / G_ZMOD4XXX_SENSOR0_DELAY_MS);
#elif BSP_CFG_RTOS == 2 // FreeRTOS
	vTaskDelay(G_ZMOD4XXX_SENSOR0_DELAY_3000 * configTICK_RATE_HZ / G_ZMOD4XXX_SENSOR0_DELAY_MS);
#else // Bare Metal
	R_BSP_SoftwareDelay(G_ZMOD4XXX_SENSOR0_DELAY_3000, BSP_DELAY_UNITS_MILLISECONDS);
#endif

	do
	{
		/* Wait for the measurement to complete */
#if G_ZMOD4XXX_SENSOR0_IRQ_ENABLE
		while (!g_zmod4xxx_irq_completed)
		{
			;
		}
		g_zmod4xxx_irq_completed = false;
#else
		err = g_zmod4xxx_sensor0.p_api->statusCheck(g_zmod4xxx_sensor0.p_ctrl);
		assert(FSP_SUCCESS == err);
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
		while (!g_zmod4xxx_i2c_completed)
		{
			;
		}
		g_zmod4xxx_i2c_completed = false;
#endif
#endif

		/* Check if a device error occurs */
		err = g_zmod4xxx_sensor0.p_api->deviceErrorCheck(g_zmod4xxx_sensor0.p_ctrl);
		assert(FSP_SUCCESS == err);
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
		while (!g_zmod4xxx_i2c_completed)
		{
			;
		}
		g_zmod4xxx_i2c_completed = false;

		if ((RM_ZMOD4XXX_EVENT_DEV_ERR_POWER_ON_RESET == g_zmod4xxx_i2c_callback_event) ||
			(RM_ZMOD4XXX_EVENT_DEV_ERR_ACCESS_CONFLICT == g_zmod4xxx_i2c_callback_event))
		{
			/* Error during read of sensor status. Please reset device. */
			while (1)
			{
				;
			}
		}
#endif

		/* Read ADC data from ZMOD4xxx sensor */
		err = g_zmod4xxx_sensor0.p_api->read(g_zmod4xxx_sensor0.p_ctrl, &zmod4xxx_raw_data);
		if (err == FSP_ERR_SENSOR_MEASUREMENT_NOT_FINISHED)
		{
#if BSP_CFG_RTOS == 1 // AzureOS
			tx_thread_sleep(G_ZMOD4XXX_SENSOR0_DELAY_50 * TX_TIMER_TICKS_PER_SECOND / G_ZMOD4XXX_SENSOR0_DELAY_MS);
#elif BSP_CFG_RTOS == 2 // FreeRTOS
			vTaskDelay(G_ZMOD4XXX_SENSOR0_DELAY_50 * configTICK_RATE_HZ / G_ZMOD4XXX_SENSOR0_DELAY_MS);
#else // Bare Metal
			R_BSP_SoftwareDelay(G_ZMOD4XXX_SENSOR0_DELAY_50, BSP_DELAY_UNITS_MILLISECONDS);
#endif
		}
	}
	while (err == FSP_ERR_SENSOR_MEASUREMENT_NOT_FINISHED);
	assert(FSP_SUCCESS == err);

#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
	while (!g_zmod4xxx_i2c_completed)
	{
		;
	}
	g_zmod4xxx_i2c_completed = false;
#endif

		/* Check if a device error occurs */
		err = g_zmod4xxx_sensor0.p_api->deviceErrorCheck(g_zmod4xxx_sensor0.p_ctrl);
		assert(FSP_SUCCESS == err);
#if G_ZMOD4XXX_SENSOR0_NON_BLOCKING
		while (!g_zmod4xxx_i2c_completed)
		{
			;
		}
		g_zmod4xxx_i2c_completed = false;

		if ((RM_ZMOD4XXX_EVENT_DEV_ERR_POWER_ON_RESET == g_zmod4xxx_i2c_callback_event) ||
			(RM_ZMOD4XXX_EVENT_DEV_ERR_ACCESS_CONFLICT == g_zmod4xxx_i2c_callback_event))
		{
			/* Error during read of sensor status. Please reset device. */
			while (1)
			{
				;
			}
		}
#endif

	/* Set the current temperature and humidity */
	err = g_zmod4xxx_sensor0.p_api->temperatureAndHumiditySet(g_zmod4xxx_sensor0.p_ctrl, temperature, humidity);
	assert(FSP_SUCCESS == err);

	/* Calculate IAQ 2nd Gen. values from ZMOD4xxx ADC data */
	err = g_zmod4xxx_sensor0.p_api->iaq2ndGenDataCalculate(g_zmod4xxx_sensor0.p_ctrl, &zmod4xxx_raw_data, p_gas_data);
	if (err == FSP_SUCCESS)
	{
		stabilization_complete = true;
	}
	else if(err == FSP_ERR_SENSOR_IN_STABILIZATION)
	{
		stabilization_complete = false;
	}
	else if (err == FSP_ERR_SENSOR_INVALID_DATA)
	{
		stabilization_complete = false;
	}
	else
	{
		assert(false);
	}

	return stabilization_complete;
}

static void ftos(char *buf, float val)
{
    if (val < 0.0f) { *buf++ = '-'; val = -val; }
    int32_t i = (int32_t)val;
    int32_t d = (int32_t)((val - (float)i) * 100.0f + 0.5f);
    if (d >= 100) { i++; d -= 100; }
    sprintf(buf, "%ld.%02ld", (long)i, (long)d);
}

volatile rm_hs300x_data_t hs300x_data;
volatile rm_zmod4xxx_iaq_2nd_data_t iaq_2nd_gen_data;


/*******************************************************************************************************************//**
 * main() is generated by the RA Configuration editor and is used to generate threads if an RTOS is used.  This function
 * is called by main() when no RTOS is used.
 **********************************************************************************************************************/
void hal_entry(void) {
	/* TODO: add your own code here */
	SCI3_UART_Init();
	R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);
	char buffer[256];

	R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_03_PIN_07, BSP_IO_LEVEL_LOW);
	R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);
	R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_03_PIN_07, BSP_IO_LEVEL_HIGH);
	R_BSP_SoftwareDelay(50, BSP_DELAY_UNITS_MILLISECONDS);
	g_comms_i2c_bus0_quick_setup();
	g_hs300x_sensor0_quick_setup();
	g_zmod4xxx_sensor0_quick_setup();


	while(1){
		g_hs300x_sensor0_quick_getting_humidity_and_temperature((rm_hs300x_data_t*)(&hs300x_data));


		float temp = (float)hs300x_data.temperature.integer_part
		           + (float)hs300x_data.temperature.decimal_part / 100.0f;

		float humi = (float)hs300x_data.humidity.integer_part
		           + (float)hs300x_data.humidity.decimal_part / 100.0f;

		g_zmod4xxx_sensor0_quick_getting_iaq_2nd_gen_data((rm_zmod4xxx_iaq_2nd_data_t*)(&iaq_2nd_gen_data), temp, humi);

		char s_temp[12], s_humi[12], s_iaq[12], s_tvoc[12], s_eco2[12], s_rel[12], s_etoh[12];
		ftos(s_temp, temp);
		ftos(s_humi, humi);
		ftos(s_iaq,  (float)iaq_2nd_gen_data.iaq);
		ftos(s_tvoc, (float)iaq_2nd_gen_data.tvoc);
		ftos(s_eco2, (float)iaq_2nd_gen_data.eco2);
		ftos(s_rel,  (float)iaq_2nd_gen_data.rel_iaq);
		ftos(s_etoh, (float)iaq_2nd_gen_data.etoh);

		double model_input[5];
		model_input[0] = (double)temp;
		model_input[1] = (double)humi;
		model_input[2] = (double)iaq_2nd_gen_data.etoh;
		model_input[3] = (double)iaq_2nd_gen_data.tvoc;
		model_input[4] = (double)iaq_2nd_gen_data.iaq;

		double model_output[4];
		score(model_input, model_output);

		int pred = 0;
		for(int i = 0; i < 4; i++){
			if(model_output[i] > model_output[pred]){
				pred = i;
			}
		}

		int new_iaq = pred + 1;
		const char* class_label[] = {"Lv1-VeryGood", "Lv2-Good", "Lv3-Medium", "Lv4-Bad"};
		char s_prob[12];
		ftos(s_prob, (float)(model_output[pred] * 100.0));
		sprintf(buffer, "T: %s; H: %s; eCO2: %s; IAQ: %d; \r\n",
						        s_temp, s_humi, s_eco2, new_iaq);

	    SCI3_UART_SendString(buffer);

		R_BSP_SoftwareDelay(3000, BSP_DELAY_UNITS_MILLISECONDS);
	}

	/* Wake up 2nd core if this is first core and we are inside a multicore project. */
#if (0 == _RA_CORE) && (1 == BSP_MULTICORE_PROJECT) && !BSP_TZ_NONSECURE_BUILD

#if BSP_TZ_SECURE_BUILD
    /* Take semaphore so 2nd core can clear it */
    R_BSP_IpcSemaphoreTake(&g_core_start_semaphore);
#endif

    R_BSP_SecondaryCoreStart();

#if BSP_TZ_SECURE_BUILD
    /* Wait for 2nd core to start and clear semaphore */
    while(FSP_ERR_IN_USE == R_BSP_IpcSemaphoreTake(&g_core_start_semaphore))
    {
        ;
    }
#endif
#endif

#if (1 == _RA_CORE) && (1 == BSP_MULTICORE_PROJECT) && BSP_TZ_SECURE_BUILD
    /* Signal to 1st core that 2nd core has started */
    R_BSP_IpcSemaphoreGive(&g_core_start_semaphore);
#endif

#if BSP_TZ_SECURE_BUILD
    /* Enter non-secure code */
    R_BSP_NonSecureEnter();
#endif
}

#if BSP_TZ_SECURE_BUILD

FSP_CPP_HEADER
BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable ();

/* Trustzone Secure Projects require at least one nonsecure callable function in order to build (Remove this if it is not required to build). */
BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable ()
{

}
FSP_CPP_FOOTER

#endif
