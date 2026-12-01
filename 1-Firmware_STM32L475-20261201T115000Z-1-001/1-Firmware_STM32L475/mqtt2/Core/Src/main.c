/* USER CODE BEGIN Header */

/**

******************************************************************************

@file : main.c
@brief : Main program body
******************************************************************************

@attention
*

Copyright (c) 2026 STMicroelectronics.
All rights reserved.
*

This software is licensed under terms that can be found in the LICENSE file
in the root directory of this software component.
If no LICENSE file comes with this software, it is provided AS-IS.
*

******************************************************************************

*/

/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "main.h"

#include "es_wifi.h"

#include "es_wifi_io.h"

/* Private includes ----------------------------------------------------------*/

/* USER CODE BEGIN Includes */

#include <stdio.h>

#include <string.h>

/* USER CODE END Includes */



/* Private typedef -----------------------------------------------------------*/

/* USER CODE BEGIN PTD */



/* USER CODE END PTD */



/* Private define ------------------------------------------------------------*/

/* USER CODE BEGIN PD */

#define HTS221_ADDR (0x5F << 1) // adresse I2C sur 8 bits

#define HTS221_WHO_AM_I 0x0F

#define HTS221_CTRL_REG1 0x20

#define HTS221_CTRL_REG2 0x21

#define HTS221_STATUS_REG 0x27

#define HTS221_TEMP_OUT_L 0x2A

#define HTS221_TEMP_OUT_H 0x2B

#define HTS221_T0_DEGC_X8 0x32

#define HTS221_T1_DEGC_X8 0x33

#define HTS221_T0_T1_MSB 0x35

#define HTS221_T0_OUT_L 0x3C

#define HTS221_T0_OUT_H 0x3D

#define HTS221_T1_OUT_L 0x3E

#define HTS221_T1_OUT_H 0x3F



#define WIFI_SSID "HUAWEI Y9S"

#define WIFI_PASSWORD "oumayaben"



#define NTP_PORT 123

#define UNIX_EPOCH_DIFF 2208988800UL // écart entre 1900 (NTP) et 1970 (Unix)

#define LSM6DSL_ADDR (0x6A << 1)

#define LIS3MDL_ADDR (0x1E << 1)

#define WHO_AM_I_REG 0x0F

#define LSM6DSL_CTRL1_XL 0x10

#define LSM6DSL_CTRL2_G 0x11

#define LSM6DSL_OUTX_L_G 0x22

#define LSM6DSL_OUTX_L_XL 0x28



#define LIS3MDL_CTRL_REG1 0x20

#define LIS3MDL_CTRL_REG2 0x21

#define LIS3MDL_CTRL_REG3 0x22

#define LIS3MDL_OUT_X_L 0x28


#define BROKER_IP 10,175,74,191

#define BROKER_PORT 1883

#define MQTT_TOPIC "stm32/capteurs"

/* USER CODE END PD */



/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */



/* USER CODE END PM */



/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c2;



RTC_HandleTypeDef hrtc;



SPI_HandleTypeDef hspi3;



UART_HandleTypeDef huart1;



/* USER CODE BEGIN PV */

ES_WIFIObject_t WifiObj;

volatile uint32_t unix_time = 0; // timestamp Unix courant, mis à jour par NTP puis incrémenté localement

uint8_t ntp_server_ip[4] = {0};



ES_WIFI_Conn_t mqtt_conn;

uint8_t mqtt_ok = 0; // 1 = connecté au broker, 0 = pas connecté

/* USER CODE END PV */



/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);

static void MX_GPIO_Init(void);

static void MX_RTC_Init(void);

static void MX_USART1_UART_Init(void);

static void MX_I2C2_Init(void);

/* USER CODE BEGIN PFP */

#ifdef __GNUC__

#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)

#else

#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)

#endif

HAL_StatusTypeDef HTS221_Init(void);

HAL_StatusTypeDef HTS221_ReadTemperature(float *temperature);

uint8_t LSM6DSL_Check(void);

uint8_t LIS3MDL_Check(void);

uint8_t LSM6DSL_InitSensor(void);

void LSM6DSL_ReadAccelGyro(float *ax, float *ay, float *az, float *gx, float *gy, float *gz);

uint8_t LIS3MDL_InitSensor(void);

void LIS3MDL_ReadMag(float *mx, float *my, float *mz);

uint8_t NTP_Sync(void);

void PrintDateTime(uint32_t ts);



uint8_t MQTT_Connect(void);

uint8_t MQTT_Publish(const char *topic, const char *msg);

/* USER CODE END PFP */





/* Private user code ---------------------------------------------------------*/

/* USER CODE BEGIN 0 */



/* USER CODE END 0 */



/**

@brief The application entry point.
@retval int
*/

int main(void)

{



/* USER CODE BEGIN 1 */



/* USER CODE END 1 */



/* MCU Configuration--------------------------------------------------------*/



/* Reset of all peripherals, Initializes the Flash interface and the Systick. */

HAL_Init();



/* USER CODE BEGIN Init */



/* USER CODE END Init */



/* Configure the system clock */

SystemClock_Config();



/* USER CODE BEGIN SysInit */



/* USER CODE END SysInit */



/* Initialize all configured peripherals */

MX_GPIO_Init();

//MX_SPI3_Init();

MX_RTC_Init();

MX_USART1_UART_Init();

MX_I2C2_Init();

/* USER CODE BEGIN 2 */

uint32_t t_start, t_connect;



if (HTS221_Init() != HAL_OK)

{

printf("Erreur: HTS221 non détecté !\r\n");

Error_Handler();

}

printf("HTS221 initialisé avec succès.\r\n");



LSM6DSL_InitSensor();

LIS3MDL_InitSensor();



if (ES_WIFI_RegisterBusIO(&WifiObj, SPI_WIFI_Init, SPI_WIFI_DeInit, SPI_WIFI_Delay,

SPI_WIFI_SendData, SPI_WIFI_ReceiveData) != ES_WIFI_STATUS_OK)

{

printf("ERREUR: Enregistrement IO WiFi echoue.\r\n");

Error_Handler();

}



t_start = HAL_GetTick();



uint8_t wifi_ok = 0;

for (int attempt = 1; attempt <= 3; attempt++)

{

if (ES_WIFI_Init(&WifiObj) == ES_WIFI_STATUS_OK)

{

wifi_ok = 1;

break;

}

HAL_Delay(1000);

}

if (!wifi_ok)

{

printf("ERREUR: Module WiFi non detecte.\r\n");

Error_Handler();

}



if (ES_WIFI_Connect(&WifiObj, WIFI_SSID, WIFI_PASSWORD, ES_WIFI_SEC_WPA2) != ES_WIFI_STATUS_OK)

{

printf("ERREUR: Connexion WiFi echouee.\r\n");

Error_Handler();

}



t_connect = HAL_GetTick();

printf("Connecte au WiFi en %lu ms\r\n", (t_connect - t_start));



if (ES_WIFI_GetNetworkSettings(&WifiObj) == ES_WIFI_STATUS_OK)

{

printf("Adresse IP : %d.%d.%d.%d\r\n",

WifiObj.NetSettings.IP_Addr[0], WifiObj.NetSettings.IP_Addr[1],

WifiObj.NetSettings.IP_Addr[2], WifiObj.NetSettings.IP_Addr[3]);

}

if (ES_WIFI_DNS_LookUp(&WifiObj, "pool.ntp.org", ntp_server_ip, 4) == ES_WIFI_STATUS_OK)

{

printf("IP serveur NTP : %d.%d.%d.%d\r\n",

ntp_server_ip[0], ntp_server_ip[1], ntp_server_ip[2], ntp_server_ip[3]);



if (!NTP_Sync())

{

printf("Avertissement: horloge non synchronisee\r\n");

}

else

{

PrintDateTime(unix_time);

}

}

else

{

printf("Echec resolution DNS pool.ntp.org\r\n");

}

mqtt_ok = MQTT_Connect();

/* USER CODE END 2 */



/* Infinite loop */

while (1)

{

float temperature, ax, ay, az, gx, gy, gz, mx, my, mz;



HTS221_ReadTemperature(&temperature);

LSM6DSL_ReadAccelGyro(&ax, &ay, &az, &gx, &gy, &gz);

LIS3MDL_ReadMag(&mx, &my, &mz);



printf("Temp=%.2fC | Accel X=%.2f Y=%.2f Z=%.2fg | Gyro X=%.1f Y=%.1f Z=%.1f dps | Mag X=%.2f Y=%.2f Z=%.2fG\r\n",

temperature, ax, ay, az, gx, gy, gz, mx, my, mz);



// envoi des mesures au broker

char json[200];

snprintf(json, sizeof(json),

"{\"ts\":%lu,\"temp\":%.2f,\"acc\":[%.2f,%.2f,%.2f],\"gyro\":[%.1f,%.1f,%.1f],\"mag\":[%.2f,%.2f,%.2f]}",

(unsigned long)unix_time, temperature, ax, ay, az, gx, gy, gz, mx, my, mz);



if (!mqtt_ok)

{

mqtt_ok = MQTT_Connect(); // on retente si pas connecté

}

else if (!MQTT_Publish(MQTT_TOPIC, json))

{

printf("MQTT: envoi rate, reconnexion au prochain tour\r\n");

ES_WIFI_StopClientConnection(&WifiObj, &mqtt_conn);

mqtt_ok = 0;

}

else

{

printf("MQTT: message envoye\r\n");

}





HAL_Delay(1000);

unix_time++;

PrintDateTime(unix_time);

}

/* USER CODE END WHILE */



/* USER CODE BEGIN 3 */

}

/* USER CODE END 3 */



/**

@brief System Clock Configuration
@retval None
*/

void SystemClock_Config(void)

{

RCC_OscInitTypeDef RCC_OscInitStruct = {0};

RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};



/** Configure the main internal regulator output voltage

*/

if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)

{

Error_Handler();

}



/** Initializes the RCC Oscillators according to the specified parameters

in the RCC_OscInitTypeDef structure.
*/

RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_MSI;

RCC_OscInitStruct.LSIState = RCC_LSI_ON;

RCC_OscInitStruct.MSIState = RCC_MSI_ON;

RCC_OscInitStruct.MSICalibrationValue = 0;

RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;

RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;

if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)

{

Error_Handler();

}



/** Initializes the CPU, AHB and APB buses clocks

*/

RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK

|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;

RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;

RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;



if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)

{

Error_Handler();

}

}



/**

@brief I2C2 Initialization Function
@param None
@retval None
*/

static void MX_I2C2_Init(void)

{



/* USER CODE BEGIN I2C2_Init 0 */



/* USER CODE END I2C2_Init 0 */



/* USER CODE BEGIN I2C2_Init 1 */



/* USER CODE END I2C2_Init 1 */

hi2c2.Instance = I2C2;

hi2c2.Init.Timing = 0x00100D14;

hi2c2.Init.OwnAddress1 = 0;

hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;

hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;

hi2c2.Init.OwnAddress2 = 0;

hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;

hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;

hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

if (HAL_I2C_Init(&hi2c2) != HAL_OK)

{

Error_Handler();

}



/** Configure Analogue filter

*/

if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)

{

Error_Handler();

}



/** Configure Digital filter

*/

if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)

{

Error_Handler();

}

/* USER CODE BEGIN I2C2_Init 2 */



/* USER CODE END I2C2_Init 2 */



}



/**

@brief RTC Initialization Function
@param None
@retval None
*/

static void MX_RTC_Init(void)

{



/* USER CODE BEGIN RTC_Init 0 */



/* USER CODE END RTC_Init 0 */



RTC_TimeTypeDef sTime = {0};

RTC_DateTypeDef sDate = {0};



/* USER CODE BEGIN RTC_Init 1 */



/* USER CODE END RTC_Init 1 */



/** Initialize RTC Only

*/

hrtc.Instance = RTC;

hrtc.Init.HourFormat = RTC_HOURFORMAT_24;

hrtc.Init.AsynchPrediv = 127;

hrtc.Init.SynchPrediv = 255;

hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;

hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;

hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;

hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;

if (HAL_RTC_Init(&hrtc) != HAL_OK)

{

Error_Handler();

}



/* USER CODE BEGIN Check_RTC_BKUP */



/* USER CODE END Check_RTC_BKUP */



/** Initialize RTC and set the Time and Date

*/

sTime.Hours = 0x0;

sTime.Minutes = 0x0;

sTime.Seconds = 0x0;

sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;

sTime.StoreOperation = RTC_STOREOPERATION_RESET;

if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD) != HAL_OK)

{

Error_Handler();

}

sDate.WeekDay = RTC_WEEKDAY_MONDAY;

sDate.Month = RTC_MONTH_JANUARY;

sDate.Date = 0x1;

sDate.Year = 0x0;



if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BCD) != HAL_OK)

{

Error_Handler();

}

/* USER CODE BEGIN RTC_Init 2 */



/* USER CODE END RTC_Init 2 */



}



/**

@brief SPI3 Initialization Function
@param None
@retval None
*/





/**

@brief USART1 Initialization Function
@param None
@retval None
*/

static void MX_USART1_UART_Init(void)

{



/* USER CODE BEGIN USART1_Init 0 */



/* USER CODE END USART1_Init 0 */



/* USER CODE BEGIN USART1_Init 1 */



/* USER CODE END USART1_Init 1 */

huart1.Instance = USART1;

huart1.Init.BaudRate = 115200;

huart1.Init.WordLength = UART_WORDLENGTH_8B;

huart1.Init.StopBits = UART_STOPBITS_1;

huart1.Init.Parity = UART_PARITY_NONE;

huart1.Init.Mode = UART_MODE_TX_RX;

huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;

huart1.Init.OverSampling = UART_OVERSAMPLING_16;

huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;

huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

if (HAL_UART_Init(&huart1) != HAL_OK)

{

Error_Handler();

}

/* USER CODE BEGIN USART1_Init 2 */



/* USER CODE END USART1_Init 2 */



}



/**

@brief GPIO Initialization Function
@param None
@retval None
*/

static void MX_GPIO_Init(void)

{

GPIO_InitTypeDef GPIO_InitStruct = {0};

/* USER CODE BEGIN MX_GPIO_Init_1 */

/* USER CODE END MX_GPIO_Init_1 */



/* GPIO Ports Clock Enable */

__HAL_RCC_GPIOE_CLK_ENABLE();

__HAL_RCC_GPIOB_CLK_ENABLE();

__HAL_RCC_GPIOC_CLK_ENABLE();



/*Configure GPIO pin Output Level */

HAL_GPIO_WritePin(GPIOE, GPIO_PIN_8|GPIO_PIN_0, GPIO_PIN_RESET);



/*Configure GPIO pin Output Level */

HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);



/*Configure GPIO pins : PE8 PE0 */

GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_0;

GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

GPIO_InitStruct.Pull = GPIO_NOPULL;

GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);



/*Configure GPIO pin : PB13 */

GPIO_InitStruct.Pin = GPIO_PIN_13;

GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

GPIO_InitStruct.Pull = GPIO_NOPULL;

GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);



/*Configure GPIO pin : PE1 */

GPIO_InitStruct.Pin = GPIO_PIN_1;

GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;

GPIO_InitStruct.Pull = GPIO_NOPULL;

HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);



/* USER CODE BEGIN MX_GPIO_Init_2 */

/*Configure GPIO pins : PB6 PB7 (USART1_TX/RX) */

GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7;

GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;

GPIO_InitStruct.Pull = GPIO_NOPULL;

GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

GPIO_InitStruct.Alternate = GPIO_AF7_USART1;

HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/*Configure GPIO pins : PB10 PB11 (I2C2_SCL/SDA) */

GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11;

GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;

GPIO_InitStruct.Pull = GPIO_PULLUP;

GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;

HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE END MX_GPIO_Init_2 */

}



/* USER CODE BEGIN 4 */

PUTCHAR_PROTOTYPE

{

HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);

return ch;

}

static int16_t T0_OUT, T1_OUT;

static float T0_degC, T1_degC;



HAL_StatusTypeDef HTS221_Init(void)

{

uint8_t data;

HAL_StatusTypeDef status;



// Vérifier le WHO_AM_I (doit retourner 0xBC)

status = HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_WHO_AM_I, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

if (status != HAL_OK || data != 0xBC)

{

return HAL_ERROR;

}



// Activer le capteur, mode continu, 1 Hz

data = 0x85; // PD=1 (power on), BDU=0, ODR=01 (1Hz)

status = HAL_I2C_Mem_Write(&hi2c2, HTS221_ADDR, HTS221_CTRL_REG1, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

if (status != HAL_OK) return status;



HAL_Delay(100);



// Lire les coefficients de calibration T0/T1

uint8_t buf[2];



HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T0_DEGC_X8, I2C_MEMADD_SIZE_8BIT, &buf[0], 1, HAL_MAX_DELAY);

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T1_DEGC_X8, I2C_MEMADD_SIZE_8BIT, &buf[1], 1, HAL_MAX_DELAY);



uint8_t msb;

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T0_T1_MSB, I2C_MEMADD_SIZE_8BIT, &msb, 1, HAL_MAX_DELAY);



uint16_t T0_degC_x8 = buf[0] | ((msb & 0x03) << 8);

uint16_t T1_degC_x8 = buf[1] | ((msb & 0x0C) << 6);



T0_degC = T0_degC_x8 / 8.0f;

T1_degC = T1_degC_x8 / 8.0f;



uint8_t t0_l, t0_h, t1_l, t1_h;

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T0_OUT_L, I2C_MEMADD_SIZE_8BIT, &t0_l, 1, HAL_MAX_DELAY);

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T0_OUT_H, I2C_MEMADD_SIZE_8BIT, &t0_h, 1, HAL_MAX_DELAY);

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T1_OUT_L, I2C_MEMADD_SIZE_8BIT, &t1_l, 1, HAL_MAX_DELAY);

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_T1_OUT_H, I2C_MEMADD_SIZE_8BIT, &t1_h, 1, HAL_MAX_DELAY);



T0_OUT = (int16_t)((t0_h << 8) | t0_l);

T1_OUT = (int16_t)((t1_h << 8) | t1_l);



return HAL_OK;

}



HAL_StatusTypeDef HTS221_ReadTemperature(float *temperature)

{

uint8_t status_reg;

uint8_t t_l, t_h;

HAL_StatusTypeDef status;



// Attendre que la donnée soit prête

do {

status = HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_STATUS_REG, I2C_MEMADD_SIZE_8BIT, &status_reg, 1, HAL_MAX_DELAY);

if (status != HAL_OK) return status;

} while (!(status_reg & 0x01)); // bit 0 = TDA (temperature data available)



HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_TEMP_OUT_L, I2C_MEMADD_SIZE_8BIT, &t_l, 1, HAL_MAX_DELAY);

HAL_I2C_Mem_Read(&hi2c2, HTS221_ADDR, HTS221_TEMP_OUT_H, I2C_MEMADD_SIZE_8BIT, &t_h, 1, HAL_MAX_DELAY);



int16_t T_OUT = (int16_t)((t_h << 8) | t_l);



// Interpolation linéaire avec les coefficients de calibration

*temperature = T0_degC + ((float)(T_OUT - T0_OUT) * (T1_degC - T0_degC)) / (float)(T1_OUT - T0_OUT);



return HAL_OK;

}

uint8_t LSM6DSL_Check(void)

{

uint8_t id;

if (HAL_I2C_Mem_Read(&hi2c2, LSM6DSL_ADDR, WHO_AM_I_REG, I2C_MEMADD_SIZE_8BIT, &id, 1, HAL_MAX_DELAY) == HAL_OK && id == 0x6A)

{

printf("LSM6DSL detecte (accelero/gyro)\r\n");

return 1;

}

printf("LSM6DSL non detecte\r\n");

return 0;

}



uint8_t LIS3MDL_Check(void)

{

uint8_t id;

if (HAL_I2C_Mem_Read(&hi2c2, LIS3MDL_ADDR, WHO_AM_I_REG, I2C_MEMADD_SIZE_8BIT, &id, 1, HAL_MAX_DELAY) == HAL_OK && id == 0x3D)

{

printf("LIS3MDL detecte (magnetometre)\r\n");

return 1;

}

printf("LIS3MDL non detecte\r\n");

return 0;

}

uint8_t LSM6DSL_InitSensor(void)

{

uint8_t data;

if (!LSM6DSL_Check()) return 0;



data = 0x40; // ODR 104Hz, +/-2g

HAL_I2C_Mem_Write(&hi2c2, LSM6DSL_ADDR, LSM6DSL_CTRL1_XL, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

data = 0x40; // ODR 104Hz, 245 dps

HAL_I2C_Mem_Write(&hi2c2, LSM6DSL_ADDR, LSM6DSL_CTRL2_G, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

HAL_Delay(50);

return 1;

}



void LSM6DSL_ReadAccelGyro(float *ax, float *ay, float *az, float *gx, float *gy, float *gz)

{

uint8_t buf[12];

HAL_I2C_Mem_Read(&hi2c2, LSM6DSL_ADDR, LSM6DSL_OUTX_L_G, I2C_MEMADD_SIZE_8BIT, buf, 12, HAL_MAX_DELAY);



int16_t raw_gx = (int16_t)(buf[1] << 8 | buf[0]);

int16_t raw_gy = (int16_t)(buf[3] << 8 | buf[2]);

int16_t raw_gz = (int16_t)(buf[5] << 8 | buf[4]);

int16_t raw_ax = (int16_t)(buf[7] << 8 | buf[6]);

int16_t raw_ay = (int16_t)(buf[9] << 8 | buf[8]);

int16_t raw_az = (int16_t)(buf[11] << 8 | buf[10]);



*gx = raw_gx * 8.75f / 1000.0f;

*gy = raw_gy * 8.75f / 1000.0f;

*gz = raw_gz * 8.75f / 1000.0f;

*ax = raw_ax * 0.061f / 1000.0f;

*ay = raw_ay * 0.061f / 1000.0f;

*az = raw_az * 0.061f / 1000.0f;

}



uint8_t LIS3MDL_InitSensor(void)

{

uint8_t data;

if (!LIS3MDL_Check()) return 0;



data = 0x70;

HAL_I2C_Mem_Write(&hi2c2, LIS3MDL_ADDR, LIS3MDL_CTRL_REG1, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

data = 0x00;

HAL_I2C_Mem_Write(&hi2c2, LIS3MDL_ADDR, LIS3MDL_CTRL_REG2, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

data = 0x00;

HAL_I2C_Mem_Write(&hi2c2, LIS3MDL_ADDR, LIS3MDL_CTRL_REG3, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);

HAL_Delay(50);

return 1;

}



void LIS3MDL_ReadMag(float *mx, float *my, float *mz)

{

uint8_t buf[6];

HAL_I2C_Mem_Read(&hi2c2, LIS3MDL_ADDR, LIS3MDL_OUT_X_L, I2C_MEMADD_SIZE_8BIT, buf, 6, HAL_MAX_DELAY);



int16_t raw_mx = (int16_t)(buf[1] << 8 | buf[0]);

int16_t raw_my = (int16_t)(buf[3] << 8 | buf[2]);

int16_t raw_mz = (int16_t)(buf[5] << 8 | buf[4]);



*mx = raw_mx / 6842.0f;

*my = raw_my / 6842.0f;

*mz = raw_mz / 6842.0f;

}







uint8_t NTP_Sync(void)

{

ES_WIFI_Conn_t ntp_conn;

uint8_t packet[48] = {0};

uint16_t sent = 0, rcvd = 0;



ntp_conn.Number = 1;

ntp_conn.Type = ES_WIFI_UDP_CONNECTION;

ntp_conn.LocalPort = 1234;

ntp_conn.RemotePort = NTP_PORT;

ntp_conn.RemoteIP[0] = ntp_server_ip[0];

ntp_conn.RemoteIP[1] = ntp_server_ip[1];

ntp_conn.RemoteIP[2] = ntp_server_ip[2];

ntp_conn.RemoteIP[3] = ntp_server_ip[3];



if (ES_WIFI_StartClientConnection(&WifiObj, &ntp_conn) != ES_WIFI_STATUS_OK)

{

printf("NTP: echec ouverture UDP\r\n");

return 0;

}



packet[0] = 0x1B; // LI=0, VN=3, Mode=3 (client NTP)



if (ES_WIFI_SendData(&WifiObj, ntp_conn.Number, packet, 48, &sent, 5000) != ES_WIFI_STATUS_OK)

{

printf("NTP: echec envoi\r\n");

return 0;

}



if (ES_WIFI_ReceiveData(&WifiObj, ntp_conn.Number, packet, 48, &rcvd, 5000) != ES_WIFI_STATUS_OK || rcvd < 48)

{

printf("NTP: pas de reponse\r\n");

return 0;

}



uint32_t secs_since_1900 = ((uint32_t)packet[40] << 24) | ((uint32_t)packet[41] << 16) |

((uint32_t)packet[42] << 8) | (uint32_t)packet[43];



unix_time = secs_since_1900 - UNIX_EPOCH_DIFF;

printf("NTP OK, timestamp Unix = %lu\r\n", unix_time);

return 1;

}

void PrintDateTime(uint32_t ts)

{

uint32_t days = ts / 86400;

uint32_t rem = ts % 86400;

uint32_t hours = rem / 3600;

uint32_t mins = (rem % 3600) / 60;

uint32_t secs = rem % 60;



uint32_t year = 1970;

// const uint16_t days_in_year[] = {365, 366}; // simplifié, approx sans vraie table de mois

while (1)

{

uint8_t leap = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0);

uint16_t len = leap ? 366 : 365;

if (days < len) break;

days -= len;

year++;

}



static const uint8_t days_per_month[] = {31,28,31,30,31,30,31,31,30,31,30,31};

uint8_t leap = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0);

uint8_t month = 0;

while (1)

{

uint8_t dim = days_per_month[month];

if (month == 1 && leap) dim = 29;

if (days < dim) break;

days -= dim;

month++;

}



printf("Date/Heure : %04lu-%02d-%02lu %02lu:%02lu:%02lu (UTC)\r\n",

year, month + 1, days + 1, hours, mins, secs);

}

//Ajout de mqtt



/* ETAPE 1 : ouvrir la connexion TCP puis dire bonjour au broker (paquet CONNECT) */

uint8_t MQTT_Connect(void)

{

uint8_t ip[4] = { BROKER_IP };

uint8_t reponse[4];

uint16_t sent = 0, recu = 0;



/* --- connexion TCP vers le PC qui a Mosquitto --- */

mqtt_conn.Number = 0; /* socket 0 (le socket 1 est utilisé par NTP) */

mqtt_conn.Type = ES_WIFI_TCP_CONNECTION; /* TCP */

mqtt_conn.LocalPort = 0;

mqtt_conn.RemotePort = BROKER_PORT;

mqtt_conn.RemoteIP[0] = ip[0];

mqtt_conn.RemoteIP[1] = ip[1];

mqtt_conn.RemoteIP[2] = ip[2];

mqtt_conn.RemoteIP[3] = ip[3];



if (ES_WIFI_StartClientConnection(&WifiObj, &mqtt_conn) != ES_WIFI_STATUS_OK)

{

printf("MQTT: connexion TCP impossible (IP ? pare-feu ? Mosquitto lance ?)\r\n");

return 0;

}



/* --- paquet CONNECT (18 octets fixes) --- */

uint8_t connect_pkt[] = {

0x10, /* type de paquet : CONNECT */

0x10, /* taille du reste : 16 octets */

0x00, 0x04, 'M','Q','T','T', /* nom du protocole */

0x04, /* version MQTT 3.1.1 */

0x02, /* option : clean session */

0x00, 0x3C, /* keep-alive = 60 secondes */

0x00, 0x04, 's','t','m','3' /* identifiant de la carte : "stm3" */

};



if (ES_WIFI_SendData(&WifiObj, 0, connect_pkt, sizeof(connect_pkt), &sent, 5000) != ES_WIFI_STATUS_OK)

{

printf("MQTT: envoi CONNECT rate\r\n");

ES_WIFI_StopClientConnection(&WifiObj, &mqtt_conn);

return 0;

}



/* --- le broker répond CONNACK : 20 02 00 00 (le dernier 00 = accepté) --- */

if (ES_WIFI_ReceiveData(&WifiObj, 0, reponse, 4, &recu, 5000) != ES_WIFI_STATUS_OK

|| recu < 4 || reponse[0] != 0x20 || reponse[3] != 0x00)

{

printf("MQTT: le broker a refuse ou n'a pas repondu\r\n");

ES_WIFI_StopClientConnection(&WifiObj, &mqtt_conn);

return 0;

}



printf("MQTT: connecte au broker !\r\n");

return 1;

}



/* ETAPE 2 : envoyer un message sur un topic (paquet PUBLISH, QoS 0) */

uint8_t MQTT_Publish(const char *topic, const char *msg)

{

uint8_t pkt[250];

uint16_t sent = 0;

uint16_t tlen = strlen(topic);

uint16_t mlen = strlen(msg);

uint16_t reste = 2 + tlen + mlen; /* taille de ce qui suit l'octet de taille */

uint16_t i = 0;



if ((5 + tlen + mlen) > sizeof(pkt)) return 0; /* message trop gros */



pkt[i++] = 0x30; /* type de paquet : PUBLISH */



/* la taille s'écrit sur 1 octet si < 128, sinon sur 2 octets */

if (reste < 128)

{

pkt[i++] = reste;

}

else

{

pkt[i++] = (reste % 128) | 0x80;

pkt[i++] = reste / 128;

}



pkt[i++] = tlen >> 8; /* longueur du topic (2 octets) */

pkt[i++] = tlen & 0xFF;

memcpy(&pkt[i], topic, tlen); i += tlen; /* le topic */

memcpy(&pkt[i], msg, mlen); i += mlen; /* le message */



return (ES_WIFI_SendData(&WifiObj, 0, pkt, i, &sent, 5000) == ES_WIFI_STATUS_OK);

}

//FIN AJOUT MQTT

/* USER CODE END 4 */



/**

@brief This function is executed in case of error occurrence.
@retval None
*/

void Error_Handler(void)

{

/* USER CODE BEGIN Error_Handler_Debug */

/* User can add his own implementation to report the HAL error return state */

__disable_irq();

while (1)

{

}

/* USER CODE END Error_Handler_Debug */

}



#ifdef USE_FULL_ASSERT

/**

@brief Reports the name of the source file and the source line number
where the assert_param error has occurred.
@param file: pointer to the source file name
@param line: assert_param error line source number
@retval None
*/

void assert_failed(uint8_t *file, uint32_t line)

{

/* USER CODE BEGIN 6 */

/* User can add his own implementation to report the file name and line number,

ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

/* USER CODE END 6 */

}

#endif /* USE_FULL_ASSERT */
